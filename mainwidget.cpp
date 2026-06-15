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

#include "mainwidget.h"

#include <QMouseEvent>

#include <cmath>


MainWidget::MainWidget()
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    m_frameTimer.start();
    u_timer.start();
}

MainWidget::~MainWidget()
{
    // Make sure the context is current when deleting the texture
    // and the buffers.
    makeCurrent();
    delete texture;
    delete pPlaneTexture;
    delete pGrasTexture;
    delete geometries;
    doneCurrent();
}

Ray MainWidget::screenPointToRay(const QPoint& mouse, int w, int h, const QMatrix4x4& proj, QMatrix4x4& view, QVector3D& camPos)
{
    int x = (mouse.x() * 2.0) / w - 1.0;
    int y = 1.0 - (mouse.y() * 2.0) / h;

    // Clip space punkt
    QVector4D clip(x, y, 1.0, 1.0);

    // in Welt coord
    QMatrix4x4 inVP = (proj * view).inverted();
    QVector4D world = inVP * clip;
    world /= world.w();

    QVector3D worldPos(world.x(), world.y(), world.z());

    Ray oRay;
    oRay.origin = camPos;
    oRay.dir = (worldPos - camPos).normalized();

    return oRay;
}

bool intersectRay(const Ray& oRay, const QVector3D& center, float radius, float target)
{
    QVector3D oc = oRay.origin - center;

    float b = QVector3D::dotProduct(oc, oRay.dir);
    float c = QVector3D::dotProduct(oc, oc) - radius * radius;
    float discriminat = b * b - c;

    float sq = sqrt(discriminat);
    float t0 = -b - sq; // closer cut Front
    float t1 = -b + sq; // far cut Backside

    target = (t0 >= 0.0f) ? t0 : t1;

    return target >= 0.0;
}

void MainWidget::mouseMoveEvent(QMouseEvent* event)
{
    if (m_bDragging && (event->buttons() & Qt::LeftButton))
    {
        QVector2D nMousePos = QVector2D(event->position());
        QVector2D nDelta = nMousePos - mousePressPosition;

        QVector3D nMouseVec = QVector3D(nDelta.y(), nDelta.x(), 0.0).normalized();

        qreal nAccelaration = nDelta.length() / 100.0;

        rotationAxis = (rotationAxis * angularSpeed + nMouseVec * nAccelaration);

        angularSpeed += nAccelaration;
        // Stop rotation when speed goes below threshold
        if (angularSpeed > 0.0){
            // Update rotation
            rotation = QQuaternion::fromAxisAndAngle(rotationAxis, angularSpeed) * rotation;

            // Request an update
            update();
        }
    }
}

void MainWidget::keyPressEvent(QKeyEvent* pEvent)
{

    if (pEvent->isAutoRepeat()) return;
    m_pressedKey.insert(pEvent->key());
}

void MainWidget::keyReleaseEvent(QKeyEvent* pEvent)
{
    if (pEvent->isAutoRepeat()) return;
    m_pressedKey.remove(pEvent->key());
}


//! [0]
void MainWidget::mousePressEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton)
    {
        // Save mouse press position
        mousePressPosition = QVector2D(e->position());
        angularSpeed = 0.0;
        m_bDragging = true;
    }
}

void MainWidget::mouseReleaseEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton)
    {
        m_bDragging = false;
        // Mouse release position - mouse press position
        QVector2D diff = QVector2D(e->position()) - mousePressPosition;

        // Rotation axis is perpendicular to the mouse position difference
        // vector
        QVector3D n = QVector3D(diff.y(), diff.x(), 0.0).normalized();

        // Accelerate angular speed relative to the length of the mouse sweep
        qreal acc = diff.length() / 100.0;

        // Calculate new rotation axis as weighted sum
        rotationAxis = (rotationAxis * angularSpeed + n * acc).normalized();

        // Increase angular speed
        angularSpeed += acc;
    }
}
//! [0]

//! [1]
void MainWidget::timerEvent(QTimerEvent *)
{
    float dT = m_frameTimer.restart() / 1000.0;
    const float dSpeed = 3.0f;

    QVector3D move(0,0,0);
    if (m_pressedKey.contains(Qt::Key_W)) move.setZ(move.z() - 1.0f);
    if (m_pressedKey.contains(Qt::Key_S)) move.setZ(move.z() + 1.0f);
    if (m_pressedKey.contains(Qt::Key_A)) move.setX(move.x() - 1.0f);
    if (m_pressedKey.contains(Qt::Key_D)) move.setX(move.x() + 1.0f);
    if (m_pressedKey.contains(Qt::Key_Q)) move.setY(move.y() - 1.0f);
    if (m_pressedKey.contains(Qt::Key_E)) move.setY(move.y() + 1.0f);

    if (!move.isNull())
        m_cameraPos += move.normalized() * dSpeed * dT;

    // Decrease angular speed (friction)
    angularSpeed *= 0.99;

    // Stop rotation when speed goes below threshold
    if (angularSpeed < 0.01) {
        angularSpeed = 0.0;
    } else {
        // Update rotation
        rotation = QQuaternion::fromAxisAndAngle(rotationAxis, angularSpeed) * rotation;

        // Request an update
    }
    update();
}
//! [1]

void MainWidget::initializeGL()
{
    initializeOpenGLFunctions();

    glClearColor(0, 0, 0, 1);

    initShaders();
    initTextures();

//! [2]
    // Enable depth buffer
    glEnable(GL_DEPTH_TEST);

    // Enable back face culling
    glEnable(GL_CULL_FACE);
//! [2]
    program.setUniformValue("grasTexture", 1);
    program.setUniformValue("transparent_gras", 4);

    QVector3D translations[100];  // vec3 reicht: x,y=0,z
    int index = 0;
    float offset = 0.1f;

    for(int z = -10; z < 10; z += 2)          // äußerer Loop: Z-Achse
    {
        for(int x = -10; x < 10; x += 2)      // innerer Loop: X-Achse
        {
            QVector3D translation;
            translation.setX((float)x + offset);
            translation.setY(0.0f);            // Gras liegt auf Bodenhöhe
            translation.setZ((float)z + offset);
            translations[index++] = translation;
        }
    }

    for(unsigned int i = 0; i < 100; i++)
    {
        program.setUniformValue(QString("u_offsets[%1]").arg(i).toUtf8().constData(), translations[i]);
    }

    geometries = new GeometryEngine;

    // Use QBasicTimer because its faster than QTimer
    timer.start(12, this);
}

//! [3]
void MainWidget::initShaders()
{
    // Compile vertex shader
    if (!program.addShaderFromSourceFile(QOpenGLShader::Vertex, ":/vshader.glsl"))
        close();

    // Compile fragment shader
    if (!program.addShaderFromSourceFile(QOpenGLShader::Fragment, ":/fshader.glsl"))
        close();

    // Link shader pipeline
    if (!program.link())
        close();

    // Bind shader pipeline for use
    if (!program.bind())
        close();
}
//! [3]

//! [4]
void MainWidget::initTextures()
{
    // Load cube.png image
    texture = new QOpenGLTexture(QImage(":/cube.png").mirrored());

    // Set nearest filtering mode for texture minification
    texture->setMinificationFilter(QOpenGLTexture::Nearest);

    // Set bilinear filtering mode for texture magnification
    texture->setMagnificationFilter(QOpenGLTexture::Linear);

    // Wrap texture coordinates by repeating
    // f.ex. texture coordinate (1.1, 1.2) is same as (0.1, 0.2)
    texture->setWrapMode(QOpenGLTexture::Repeat);

    // Load Plane Texture
    pPlaneTexture = new QOpenGLTexture(QImage(":/gras.png"));

    pPlaneTexture->setMinMagFilters(QOpenGLTexture::LinearMipMapLinear, QOpenGLTexture::Linear);
    //pPlaneTexture->setMinificationFilter(QOpenGLTexture::);
    //pPlaneTexture->setMagnificationFilter(QOpenGLTexture::Linear);
    pPlaneTexture->setWrapMode(QOpenGLTexture::Repeat);
    pPlaneTexture->setMaximumAnisotropy(16);

    // load Gras Texture
    pGrasTexture = new QOpenGLTexture(QImage(":/transparent_gras.png"));
    pGrasTexture->setMinMagFilters(QOpenGLTexture::Linear, QOpenGLTexture::Linear);
    pGrasTexture->setWrapMode(QOpenGLTexture::Repeat);

}
//! [4]

//! [5]
void MainWidget::resizeGL(int w, int h)
{
    // Calculate aspect ratio
    qreal aspect = qreal(w) / qreal(h ? h : 1);

    // Set near plane to 3.0, far plane to 7.0, field of view 45 degrees
    const qreal zNear = 3.0, zFar = 20.0, fov = 60.0;

    // Reset projection
    projection.setToIdentity();

    // Set perspective projection
    projection.perspective(fov, aspect, zNear, zFar);
}
//! [5]

void MainWidget::paintGL()
{
    // Clear color and depth buffer
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    float t = u_timer.elapsed() / 1000.0;

    QMatrix4x4 view;
    view.translate(-m_cameraPos);
    texture->bind(0);
    pPlaneTexture->bind(1);
    pGrasTexture->bind(4);

    QMatrix4x4 wall;
    wall.setToIdentity();

    program.setUniformValue("mvp_matrix", projection * view * wall);
    program.setUniformValue("m_matrix", wall);
    program.setUniformValue("time", u_timer.elapsed() / 1000.0f);
    program.setUniformValue("u_useSecond", 4);
    glDisable(GL_CULL_FACE);
    geometries->drawGrasGeometry(&program);
    glEnable(GL_CULL_FACE);

    QMatrix4x4 ball;
    QVector3D ballPos(5.0f, 0.0f, 5.0f);

    program.setUniformValue("u_ballPos", ballPos);
    program.setUniformValue("u_useSecond", 3);
    geometries->drawBallGeometry(&program);

    QMatrix4x4 light;
    QVector3D lightpos(sin(t) * -5.0f, 6.0f, cos(t) * -5.0f);

    program.setUniformValue("u_lightPos", lightpos);
    program.setUniformValue("u_ambient", 0.15f);

    light.translate(lightpos);
    light.scale(0.5f);

    program.setUniformValue("mvp_matrix", projection * view * light);
    program.setUniformValue("m_matrix", light);
    program.setUniformValue("u_useSecond", 2);
    geometries->drawLightGeometry(&program);

//! [6]
    // Calculate model view transformation
    QMatrix4x4 matrix;
    matrix.translate(0.0, 2.0, 0.0);
    matrix.rotate(rotation);
    // Set modelview-projection matrix
    program.setUniformValue("mvp_matrix", projection * view * matrix);
    program.setUniformValue("m_matrix", matrix);
    program.setUniformValue("time", u_timer.elapsed() / 1000.0f);

    // Use texture unit 0 which contains cube.png
    program.setUniformValue("texture", 0);
    program.setUniformValue("u_useSecond", 0);
    geometries->drawCubeGeometry(&program);

    //draw the Plane
    QMatrix4x4 oPlaneMatix;
    oPlaneMatix.translate(0.0, 0.0, 0.0);
    oPlaneMatix.scale(20.0,1.0,20.0);

    // Set modelview-projection matrix
    program.setUniformValue("mvp_matrix", projection * view * oPlaneMatix);
    program.setUniformValue("m_matrix", oPlaneMatix);
    program.setUniformValue("u_useSecond", 1);
    program.setUniformValue("u_tile", 20.0f);

    geometries->drawPlaneGeometry(&program);

}
