#ifndef DR_GUEST_MARIO_SUPERSTAR_BASEBALL_H
#define DR_GUEST_MARIO_SUPERSTAR_BASEBALL_H

#include "../DrGuestGcn.h"

class MarioSuperstarBaseball : public DrGuestGcn
{
  Q_OBJECT

public:
  MarioSuperstarBaseball(QObject *parent = nullptr);

  const char *name(void) const override { return "Mario Superstar Baseball"; }
  dr_guest id(void) const override { return DR_GUEST_MARIOSUPERSTARBASEBALL; }
  const char *state(void) const override { return "mariosuperstarbaseball"; }

  const dr_mp_minigame_t *minigames(void) const override;
  dr_minigame_result_t result(unsigned index) override;
  dr_sync_validator_t syncValidator(void) override;

protected:
  void onLoad(const DrGameData &data) override;
  void onFrame(void) override;

private:
  void loadMinigame(void);
  void applyCpus(void);
  void cacheRanks(void);
  void applyTurnOrder(void);
  void updateGolfMode(void);

  int m_minigame = 0;               /* `msb_minigame` to load */
  bool m_loaded = false;            /* loader writes done */
  bool m_readySeen = false;         /* reached the ready status (0x21) */
  bool m_started = false;           /* mini-game began and CPUs were applied */
  bool m_finished = false;          /* mini-game ended */
  int m_ranks[4] = { 0, 0, 0, 0 };  /* final placement per port, 1 = first */
  bool m_startChosen = false;       /* START GAME chosen on the ready screen */
  bool m_turnOrderApplied = false;  /* turn order sorted by board placement */
  int m_golfAuthority = -1;         /* netplay golf mode authority requested, -1 = off */
};

#endif
