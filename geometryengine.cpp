/****************************************************************************
**
** Copyright (C) 2016 The Qt Company Ltd.
** Contact: https://www.qt.io/licensing/
**
** This file is part of the QtCore module of the Qt Toolkit.
**
** $QT_BEGIN_LICENSE:BSD$
** Commercial License Usage
** Licensees holding valid commercial Qt licenses may use this file in
** accordance with the commercial license agreement provided with the
** Software or, alternatively, in accordance with the terms contained in
** a written agreement between you and The Qt Company. For licensing terms
** and conditions see https://www.qt.io/terms-conditions. For further
** information use the contact form at https://www.qt.io/contact-us.
**
** BSD License Usage
** Alternatively, you may use this file under the terms of the BSD license
** as follows:
**
** "Redistribution and use in source and binary forms, with or without
** modification, are permitted provided that the following conditions are
** met:
**   * Redistributions of source code must retain the above copyright
**     notice, this list of conditions and the following disclaimer.
**   * Redistributions in binary form must reproduce the above copyright
**     notice, this list of conditions and the following disclaimer in
**     the documentation and/or other materials provided with the
**     distribution.
**   * Neither the name of The Qt Company Ltd nor the names of its
**     contributors may be used to endorse or promote products derived
**     from this software without specific prior written permission.
**
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
** "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
** LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
** A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
** OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
** SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
** LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
** DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
** THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
** (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
** OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE."
**
** $QT_END_LICENSE$
**
****************************************************************************/

#include "geometryengine.h"

#include <QVector2D>
#include <QVector3D>

struct VertexData
{
    QVector3D position;
    QVector2D texCoord;
    QVector3D normal;
};

//! [0]
GeometryEngine::GeometryEngine()
    : indexBuf(QOpenGLBuffer::IndexBuffer),
    aPLaneIndexBuf(QOpenGLBuffer::IndexBuffer),
    aLightIndexBuffer(QOpenGLBuffer::IndexBuffer),
    aGrasIndexBuffer(QOpenGLBuffer::IndexBuffer)
{
    initializeOpenGLFunctions();

    // Generate 2 VBOs
    arrayBuf.create();
    indexBuf.create();

    aPlaneArrayBuf.create();
    aPLaneIndexBuf.create();

    aLightArrayBuffer.create();
    aLightIndexBuffer.create();

    aGrasIndexBuffer.create();
    aGrasArrayBuffer.create();

    // Initializes geometry and transfers it to VBOs
    initCubeGeometry();
    initPlaneGeometry();
    initLightGeometry();
    initGrasGeometry();
}

GeometryEngine::~GeometryEngine()
{
    arrayBuf.destroy();
    indexBuf.destroy();

    aPlaneArrayBuf.destroy();
    aPLaneIndexBuf.destroy();

    aLightArrayBuffer.destroy();
    aLightIndexBuffer.destroy();
}

void GeometryEngine::drawGrasGeometry(QOpenGLShaderProgram* pProgram)
{
    aGrasArrayBuffer.bind();
    aGrasIndexBuffer.bind();

    quintptr pOffset = 0;

    int vertexLocation = pProgram->attributeLocation("a_position");
    pProgram->enableAttributeArray(vertexLocation);
    pProgram->setAttributeBuffer(vertexLocation, GL_FLOAT, pOffset, 3, sizeof(VertexData));

    pOffset += sizeof(QVector3D);

    int texcoordLocation = pProgram->attributeLocation("a_texcoord");
    pProgram->enableAttributeArray(texcoordLocation);
    pProgram->setAttributeBuffer(texcoordLocation, GL_FLOAT, pOffset, 2, sizeof(VertexData));

    pOffset += sizeof(QVector2D);

    int normalLocation = pProgram->attributeLocation("a_normal");
    pProgram->enableAttributeArray(normalLocation);
    pProgram->setAttributeBuffer(normalLocation, GL_FLOAT, pOffset, 3, sizeof(VertexData));

    glDrawElementsInstanced(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, nullptr, 100);
}

int GeometryEngine::drawSphere(const float radius, const int nStacks, const int nSlices, QOpenGLBuffer& aSphereArrayBuffer, QOpenGLBuffer& aSphereIndexBuffer)
{
    QVector<VertexData> verticies;
    QVector<GLushort> indicies;


    for (int i = 0; i <= nStacks; i++)
    {
        float v = float(i) / float(nStacks);
        float phi = v * float(M_PI);
        float y = cos(phi);
        float r = sin(phi);

        for (int j = 0; j <= nSlices; j++)
        {
            float u = float(j) / float(nSlices);
            float theta = u * 2.0f * float(M_PI);
            float x = r * cos(theta);
            float z = r * sin(theta);

            VertexData oVD;
            oVD.position = QVector3D(x,y,z);
            oVD.texCoord = QVector2D(u, v);
            verticies.append(oVD);
        }
    }

    for (int i = 0; i < nStacks; i++){
        for (int j = 0; j < nSlices; j++) {
            GLushort row1 = i * (nSlices + 1) + j;
            GLushort row2 = (i + 1) * (nSlices + 1) + j;

            indicies.append(row1);
            indicies.append(row2);
            indicies.append(row1 + 1);

            indicies.append(row1 + 1);
            indicies.append(row2);
            indicies.append(row2 + 1);

        }
    }

    aSphereArrayBuffer.bind();
    aSphereArrayBuffer.allocate(verticies.constData(), verticies.size() * sizeof(VertexData));

    aSphereIndexBuffer.bind();
    aSphereIndexBuffer.allocate(indicies.constData(), indicies.size() * sizeof(GLushort));

    return indicies.size();

}

void GeometryEngine::initGrasGeometry()
{
    VertexData vertices[] = {
     // --- Quad 1: in der XY-Ebene (z=0) ---
     {QVector3D(-1.0f, 0.0f, 0.0f), QVector2D(0.0f, 1.0f), QVector3D(0,0,1)},
     {QVector3D( 1.0f, 0.0f, 0.0f), QVector2D(1.0f, 1.0f), QVector3D(0,0,1)},
     {QVector3D(-1.0f, 2.0f, 0.0f), QVector2D(0.0f, 0.0f), QVector3D(0,0,1)},
     {QVector3D( 1.0f, 2.0f, 0.0f), QVector2D(1.0f, 0.0f), QVector3D(0,0,1)},
     };

    GLushort indices[] = {
        0, 1, 2,
        1, 3, 2,
    };

    aGrasArrayBuffer.bind();
    aGrasArrayBuffer.allocate(vertices, 4 * sizeof(VertexData));

    aGrasIndexBuffer.bind();
    aGrasIndexBuffer.allocate(indices, 6 * sizeof(GLushort));
}

void GeometryEngine::initLightGeometry()
{
    m_lightIndexCOunt = drawSphere(1.0f, 16, 24, aLightArrayBuffer, aLightIndexBuffer);
}

void GeometryEngine::initPlaneGeometry()
{
    const float tile = 20.0f;
    VertexData vertices[] = {
            {QVector3D(-1.0f, 0.0f, -1.0f), QVector2D(0.0f, 0.0f), QVector3D(0,1,0)}, // v0
            {QVector3D(1.0f, 0.0f,  -1.0f), QVector2D(tile, 0.0f), QVector3D(0,1,0)}, // v1
            {QVector3D(-1.0f, 0.0f,  1.0f), QVector2D(0.0f, tile), QVector3D(0,1,0)}, // v2
            {QVector3D(1.0f, 0.0f,  1.0f), QVector2D(tile, tile), QVector3D(0,1,0)},  // v3
        };

    GLushort indices[] = {
        0,2,1,
        1,2,3
    };

    aPlaneArrayBuf.bind();
    aPlaneArrayBuf.allocate(vertices, 4 * sizeof(VertexData));

    aPLaneIndexBuf.bind();
    aPLaneIndexBuf.allocate(indices, 6 * sizeof(GLushort));

}

void GeometryEngine::initCubeGeometry()
{
    // For cube we would need only 8 vertices but we have to
    // duplicate vertex for each face because texture coordinate
    // is different.
    VertexData vertices[] = {
        // Face 0  (+Z)
        {QVector3D(-1,-1, 1), QVector2D(0.0f, 0.0f),  QVector3D(0,0,1)},
        {QVector3D( 1,-1, 1), QVector2D(0.33f,0.0f),  QVector3D(0,0,1)},
        {QVector3D(-1, 1, 1), QVector2D(0.0f, 0.5f),  QVector3D(0,0,1)},
        {QVector3D( 1, 1, 1), QVector2D(0.33f,0.5f),  QVector3D(0,0,1)},
        // Face 1  (+X)
        {QVector3D( 1,-1, 1), QVector2D(0.0f, 0.5f),  QVector3D(1,0,0)},
        {QVector3D( 1,-1,-1), QVector2D(0.33f,0.5f),  QVector3D(1,0,0)},
        {QVector3D( 1, 1, 1), QVector2D(0.0f, 1.0f),  QVector3D(1,0,0)},
        {QVector3D( 1, 1,-1), QVector2D(0.33f,1.0f),  QVector3D(1,0,0)},
        // Face 2  (-Z)
        {QVector3D( 1,-1,-1), QVector2D(0.66f,0.5f),  QVector3D(0,0,-1)},
        {QVector3D(-1,-1,-1), QVector2D(1.0f, 0.5f),  QVector3D(0,0,-1)},
        {QVector3D( 1, 1,-1), QVector2D(0.66f,1.0f),  QVector3D(0,0,-1)},
        {QVector3D(-1, 1,-1), QVector2D(1.0f, 1.0f),  QVector3D(0,0,-1)},
        // Face 3  (-X)
        {QVector3D(-1,-1,-1), QVector2D(0.66f,0.0f),  QVector3D(-1,0,0)},
        {QVector3D(-1,-1, 1), QVector2D(1.0f, 0.0f),  QVector3D(-1,0,0)},
        {QVector3D(-1, 1,-1), QVector2D(0.66f,0.5f),  QVector3D(-1,0,0)},
        {QVector3D(-1, 1, 1), QVector2D(1.0f, 0.5f),  QVector3D(-1,0,0)},
        // Face 4  (-Y)
        {QVector3D(-1,-1,-1), QVector2D(0.33f,0.0f),  QVector3D(0,-1,0)},
        {QVector3D( 1,-1,-1), QVector2D(0.66f,0.0f),  QVector3D(0,-1,0)},
        {QVector3D(-1,-1, 1), QVector2D(0.33f,0.5f),  QVector3D(0,-1,0)},
        {QVector3D( 1,-1, 1), QVector2D(0.66f,0.5f),  QVector3D(0,-1,0)},
        // Face 5  (+Y)
        {QVector3D(-1, 1, 1), QVector2D(0.33f,0.5f),  QVector3D(0,1,0)},
        {QVector3D( 1, 1, 1), QVector2D(0.66f,0.5f),  QVector3D(0,1,0)},
        {QVector3D(-1, 1,-1), QVector2D(0.33f,1.0f),  QVector3D(0,1,0)},
        {QVector3D( 1, 1,-1), QVector2D(0.66f,1.0f),  QVector3D(0,1,0)}
    };

    // Indices for drawing cube faces using triangle strips.
    // Triangle strips can be connected by duplicating indices
    // between the strips. If connecting strips have opposite
    // vertex order then last index of the first strip and first
    // index of the second strip needs to be duplicated. If
    // connecting strips have same vertex order then only last
    // index of the first strip needs to be duplicated.
    GLushort indices[] = {
         0,  1,  2,  3,  3,     // Face 0 - triangle strip ( v0,  v1,  v2,  v3)
         4,  4,  5,  6,  7,  7, // Face 1 - triangle strip ( v4,  v5,  v6,  v7)
         8,  8,  9, 10, 11, 11, // Face 2 - triangle strip ( v8,  v9, v10, v11)
        12, 12, 13, 14, 15, 15, // Face 3 - triangle strip (v12, v13, v14, v15)
        16, 16, 17, 18, 19, 19, // Face 4 - triangle strip (v16, v17, v18, v19)
        20, 20, 21, 22, 23      // Face 5 - triangle strip (v20, v21, v22, v23)
    };

//! [1]
    // Transfer vertex data to VBO 0
    arrayBuf.bind();
    arrayBuf.allocate(vertices, 24 * sizeof(VertexData));

    // Transfer index data to VBO 1
    indexBuf.bind();
    indexBuf.allocate(indices, 34 * sizeof(GLushort));
//! [1]
}

void GeometryEngine::drawLightGeometry(QOpenGLShaderProgram* pProgram)
{
    aLightArrayBuffer.bind();
    aLightIndexBuffer.bind();

    quintptr pOffset = 0;

    int vertexLocation = pProgram->attributeLocation("a_position");
    pProgram->enableAttributeArray(vertexLocation);
    pProgram->setAttributeBuffer(vertexLocation, GL_FLOAT, pOffset, 3, sizeof(VertexData));

    pOffset += sizeof(QVector3D);

    int texcoordLocation = pProgram->attributeLocation("a_texcoord");
    pProgram->enableAttributeArray(texcoordLocation);
    pProgram->setAttributeBuffer(texcoordLocation, GL_FLOAT, pOffset, 2, sizeof(VertexData));

    pOffset += sizeof(QVector2D);

    int normalLocation = pProgram->attributeLocation("a_normal");
    pProgram->enableAttributeArray(normalLocation);
    pProgram->setAttributeBuffer(normalLocation, GL_FLOAT, pOffset, 3, sizeof(VertexData));

    glDrawElements(GL_TRIANGLES, m_lightIndexCOunt, GL_UNSIGNED_SHORT, nullptr);
}

void GeometryEngine::drawBallGeometry(QOpenGLShaderProgram* pProgram)
{
    aBallArrayBuffer.bind();
    aBallIndexBuffer.bind();

    quintptr pOffset = 0;

    int vertexLocation = pProgram->attributeLocation("a_position");
    pProgram->enableAttributeArray(vertexLocation);
    pProgram->setAttributeBuffer(vertexLocation, GL_FLOAT, pOffset, 3, sizeof(VertexData));

    pOffset += sizeof(QVector3D);

    int textcoordLoation = pProgram->attributeLocation("a_textcoord");
    pProgram->enableAttributeArray(textcoordLoation);
    pProgram->setAttributeBuffer(textcoordLoation, GL_FLOAT, pOffset, 2, sizeof(VertexData));

    pOffset += sizeof(QVector2D);

    int normalLocation = pProgram->attributeLocation("a_normal");
    pProgram->enableAttributeArray(normalLocation);
    pProgram->setAttributeBuffer(normalLocation, GL_FLOAT, pOffset, 3, sizeof(VertexData));
}

//! [2]
void GeometryEngine::drawCubeGeometry(QOpenGLShaderProgram *program)
{
    // Tell OpenGL which VBOs to use
    arrayBuf.bind();
    indexBuf.bind();

    // Offset for position
    quintptr offset = 0;

    // Tell OpenGL programmable pipeline how to locate vertex position data
    int vertexLocation = program->attributeLocation("a_position");
    program->enableAttributeArray(vertexLocation);
    program->setAttributeBuffer(vertexLocation, GL_FLOAT, offset, 3, sizeof(VertexData));

    // Offset for texture coordinate
    offset += sizeof(QVector3D);

    // Tell OpenGL programmable pipeline how to locate vertex texture coordinate data
    int texcoordLocation = program->attributeLocation("a_texcoord");
    program->enableAttributeArray(texcoordLocation);
    program->setAttributeBuffer(texcoordLocation, GL_FLOAT, offset, 2, sizeof(VertexData));

    offset += sizeof(QVector2D);

    int normalLocation = program->attributeLocation("a_normal");
    program->enableAttributeArray(normalLocation);
    program->setAttributeBuffer(normalLocation, GL_FLOAT, offset, 3, sizeof(VertexData));

    // Draw cube geometry using indices from VBO 1
    glDrawElements(GL_TRIANGLE_STRIP, 34, GL_UNSIGNED_SHORT, nullptr);
}
//! [2]

void GeometryEngine::drawPlaneGeometry(QOpenGLShaderProgram* pProgram)
{
    aPlaneArrayBuf.bind();
    aPLaneIndexBuf.bind();

    quintptr pOffset = 0;

    int nVertexLocation = pProgram->attributeLocation("a_position");

    pProgram->enableAttributeArray(nVertexLocation);
    pProgram->setAttributeBuffer(nVertexLocation, GL_FLOAT, pOffset, 3, sizeof(VertexData));

    pOffset += sizeof(QVector3D);

    int nTextCoordLocation = pProgram->attributeLocation("a_texcoord");
    pProgram->enableAttributeArray(nTextCoordLocation);
    pProgram->setAttributeBuffer(nTextCoordLocation, GL_FLOAT, pOffset, 2, sizeof(VertexData));

    pOffset += sizeof(QVector2D);

    int normalLocation = pProgram->attributeLocation("a_normal");
    pProgram->enableAttributeArray(normalLocation);
    pProgram->setAttributeBuffer(normalLocation, GL_FLOAT, pOffset, 3, sizeof(VertexData));

    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, nullptr);
}









