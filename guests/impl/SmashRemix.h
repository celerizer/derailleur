#ifndef DR_GUEST_SMASH_REMIX_H
#define DR_GUEST_SMASH_REMIX_H

#include "../DrGuestN64.h"

class SmashRemix : public DrGuestN64
{
  Q_OBJECT

public:
  SmashRemix(QObject *parent = nullptr);
  const char *name(void) const override { return "Smash Remix"; }
  dr_guest id(void) const override { return DR_GUEST_SMASHREMIX; }
  dr_core coreId(void) const override { return DR_CORE_MUPEN64PLUSNEXT; }
  const char *rom(void) const override { return "smashremix.z64"; }
  const char *state(void) const override { return "smashremix"; }

  dr_minigame_result_t result(unsigned index) override;
  const dr_mp_minigame_t *minigames(void) const override;
  void onLoad(const DrGameData &data) override;
  void onPrepare(const DrGameData &data) override;

private:
  void applyPlayers(void);
  void writeCharacterIcons(void);
  void onFrame(void);

  dr_character m_slotCharacters[4] = {};
  int m_slotToIndex[4] = { -1, -1, -1, -1 };
  int8_t m_prevStocks[4] = { -1, -1, -1, -1 };
  uint8_t m_winners = 0;
  int m_placement[4] = { -1, -1, -1, -1 };
  unsigned m_eliminationCount = 0;
  int m_startDelay = 0; /* frames to hold the overlay before starting the mini-game */
};

#endif
