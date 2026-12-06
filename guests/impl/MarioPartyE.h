#ifndef DR_GUEST_MARIO_PARTY_E_H
#define DR_GUEST_MARIO_PARTY_E_H

#include "../DrGuestRetro.h"

class MarioPartyE : public DrGuestRetro
{
  Q_OBJECT

public:
  MarioPartyE(QObject *parent = nullptr);
  const char *name() const override { return "Mario Party-e"; }
  dr_guest id() const override { return DR_GUEST_MARIOPARTYE; }
  dr_core coreId() const override { return DR_CORE_MGBA; }
  const char *rom() const override { return "e-Reader (USA).gba"; }

  dr_minigame_result_t result(unsigned index) override;
  const dr_mp_minigame_t *minigames() const override;

  void onLoad(const DrGameData &data) override;

protected:
  void onFrame() override;

private:
  void runTimeBombTicks();

  unsigned m_winners = 0;
};

#endif
