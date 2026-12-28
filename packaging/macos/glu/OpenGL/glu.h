// The OSXCross Open SDK has no GLU header. These are the only two GLU functions
// that Plater uses, written with plain OpenGL. Used by the macOS cross build.
#pragma once

#include <math.h>
#include <OpenGL/gl.h>

static inline void gluPerspective(double fovy, double aspect, double zNear, double zFar)
{
    double top = zNear*tan(fovy*3.14159265358979323846/360.0);
    double right = top*aspect;
    glFrustum(-right, right, -top, top, zNear, zFar);
}

static inline void gluLookAt(double eyeX, double eyeY, double eyeZ,
        double centerX, double centerY, double centerZ,
        double upX, double upY, double upZ)
{
    // f: forward, s: side, u: up
    double fx = centerX-eyeX, fy = centerY-eyeY, fz = centerZ-eyeZ;
    double n = sqrt(fx*fx + fy*fy + fz*fz);
    fx /= n; fy /= n; fz /= n;
    double sx = fy*upZ - fz*upY, sy = fz*upX - fx*upZ, sz = fx*upY - fy*upX;
    n = sqrt(sx*sx + sy*sy + sz*sz);
    sx /= n; sy /= n; sz /= n;
    double ux = sy*fz - sz*fy, uy = sz*fx - sx*fz, uz = sx*fy - sy*fx;
    // Column-major order
    GLdouble m[16] = {
        sx, ux, -fx, 0,
        sy, uy, -fy, 0,
        sz, uz, -fz, 0,
        0,  0,  0,   1
    };
    glMultMatrixd(m);
    glTranslated(-eyeX, -eyeY, -eyeZ);
}
