#include "DrHostDolphin.h"
#include "../DrPaths.h"

#include <QRetro.h>

DrHostDolphin::DrHostDolphin(DrRetroDolphin *retro, QObject *parent)
  : DrHostRetro(parent)
  , m_dolphin(retro)
{
  m_dolphin->setParent(this);
  m_dolphin->setCore(new QRetro());
  setRetro(m_dolphin);
  dr_apply_global_core_options(core(), DR_CORE_DOLPHIN);
  m_retro->setCorePath(DrPaths::instance().corePath(DR_CORE_DOLPHIN).toStdString());

  /* Pretend not to support gyro/accel so IR works */
  core()->setEnvironmentCallbackSupported(RETRO_ENVIRONMENT_GET_SENSOR_INTERFACE, false);
}
