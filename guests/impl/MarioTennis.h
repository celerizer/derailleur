#ifndef DR_GUEST_MARIO_TENNIS_H
#define DR_GUEST_MARIO_TENNIS_H

#include "../DrGuestN64.h"

class MarioTennis : public DrGuestN64
{
  Q_OBJECT

public:
  MarioTennis(QObject *parent = nullptr);
  const char *name(void) const override { return "Mario Tennis"; }
  dr_guest id(void) const override { return DR_GUEST_MARIOTENNIS; }
  dr_core coreId(void) const override { return DR_CORE_MUPEN64PLUSNEXT; }
  const char *rom(void) const override { return "Mario Tennis (USA).z64"; }
  const char *state(void) const override { return "mariotennis"; }

  /* mupen ignores GameShark codes for the first 60 VIs after boot, and the state's
   * match load (where the intro and trail cheats act) comes sooner than that */
  unsigned bootFrames(void) const override { return 64; }

  dr_minigame_result_t result(unsigned index) override;
  const dr_mp_minigame_t *minigames(void) const override;
  void onPrepare(const DrGameData &data) override;
  void onLoad(const DrGameData &data) override;

private:
  void applyTeams(bool solo);
  void onFrame(void);
  void recolorModels(void);
  bool ringShotScore(unsigned slot, uint32_t *score);
  bool teamWon(unsigned team);

  unsigned m_winners = 0;
  unsigned m_recolorFrames = 0;
  unsigned m_explanationFrames = 0;
  int64_t m_sfxVolume = 0x7FFF;
  unsigned m_patches = 0; /* bitmask of the character patches in play */
};

#endif
