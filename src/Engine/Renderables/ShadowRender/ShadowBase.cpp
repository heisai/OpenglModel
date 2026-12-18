#include "ShadowBase.h"

#include <QDebug>
#include <QOpenGLContext>

bool ShadowBase::initialize(int width, int height)
{
	if (!QOpenGLContext::currentContext() || !initializeOpenGLFunctions())
	{
		qWarning() << "ShadowBase: failed to initialize OpenGL functions";
		return false;
	}
	return onInitialize(width, height);
}
