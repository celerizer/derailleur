#ifndef DR_GUEST_MD_H
#define DR_GUEST_MD_H

#include "DrGuestRetro.h"
#include "../retro/DrRetroMD.h"

/// Base for a guest running an MD/GENESIS, 32x, CD Master System, SG-1000 game, held in a DrRetroMD.
class DrGuestMD : public DrGuestRetro
{
  Q_OBJECT

public:
  DrGuestMD(QObject *parent = nullptr)
    : DrGuestRetro(parent)
  {
    setRetro(new DrRetroMD(this));
  }

  unsigned bootFrames() const override { return 16; }
};

#endif
