#ifndef DR_RETRO_MD_H
#define DR_RETRO_MD_H

#include "DrRetro.h"

/// Helper class for a DrRetro instance that plays a Sega Mega Drive game
class DrRetroMD : public DrRetro
{
  Q_OBJECT

public:
  DrRetroMD(QObject *parent = nullptr)
    : DrRetro(parent)
  {
    m_endianness = DR_ENDIANNESS_BIG;
  }

  void setCore(QRetro *core) override
  {
    DrRetro::setCore(core);
    if (!m_core)
      return;

    m_core->setBilinearFilter(false);
    m_core->setIntegerScaling(true);
  }

};

#endif
