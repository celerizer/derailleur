#ifndef DR_GUEST_DONKEY_KONG_64_H
#define DR_GUEST_DONKEY_KONG_64_H

#include "../DrGuestN64.h"

class DonkeyKong64 : public DrGuestN64
{
  Q_OBJECT

public:
  DonkeyKong64(QObject *parent = nullptr);

  const char *name() const override { return "Donkey Kong 64"; }
  dr_guest id() const override { return DR_GUEST_DONKEYKONG64; }
  dr_core coreId() const override { return DR_CORE_MUPEN64PLUSNEXT; }
  const char *rom() const override { return "Donkey Kong 64 (USA).z64"; }
  const char *state() const override { return "donkeykong64"; }

  const dr_mp_minigame_t *minigames() const override;
  dr_minigame_result_t result(unsigned index) override;
  //dr_sync_validator_t syncValidator(void) override;

protected:
  void onPrepare(const DrGameData &data) override;
  void onLoad(const DrGameData &data) override;
  void onFrame() override;

  void setupMultiplayer(const int8_t playerCount);
  signed computeWinners();

private:
  int m_slotToIndex[4] = { -1, -1, -1, -1 }; // in-game slot -> board index, -1 if unused
  int m_winnerIndex = -1;
  int m_guestState = -1; // Custom state to keep everything in track

  int m_soloState = 0;
  // 1 = Player won the minigame
  // 2 = Player lost the minigame
};

#endif
