#ifndef DR_GUEST_KIRBY_64_H
#define DR_GUEST_KIRBY_64_H

#include "../DrGuestN64.h"

class Kirby64 : public DrGuestN64
{
  Q_OBJECT

public:
  Kirby64(QObject *parent = nullptr);
  const char *name() const override { return "Kirby 64: The Crystal Shards"; }
  dr_guest id() const override { return DR_GUEST_KIRBY64; }
  dr_core coreId() const override { return DR_CORE_MUPEN64PLUSNEXT; }
  const char *rom() const override { return "Kirby 64 - The Crystal Shards (USA).z64"; }
  const char *state() const override { return "kirby64"; }

  dr_minigame_result_t result(unsigned index) override;
  const dr_mp_minigame_t *minigames() const override;
  dr_sync_validator_t syncValidator(void) override;

private:
  void onFrame() override;
  void onLoad(const DrGameData &data) override;
  void onPrepare(const DrGameData &data) override;
  void writePlayerIcons(const DrGameData &data);

  int m_slotToIndex[4] = { 0, 1, 2, 3 }; // in-game slot -> board player index
  int m_minigameFrames = 0;
  int m_winnerIndex = -1;

  int m_aPressDelay = 0;   // frames after load before forcing a P1 A press (0 = idle)
  int m_aReleaseDelay = 0; // frames to hold the forced A before releasing + starting
};

#endif
