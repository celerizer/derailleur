#ifndef DR_GUEST_BANJO_TOOIE_H
#define DR_GUEST_BANJO_TOOIE_H

#include "../DrGuestN64.h"

class BanjoTooie : public DrGuestN64
{
  Q_OBJECT

public:
  BanjoTooie(QObject *parent = nullptr);
  const char *name(void) const override { return "Banjo-Tooie"; }
  dr_guest id(void) const override { return DR_GUEST_BANJOTOOIE; }
  dr_core coreId(void) const override { return DR_CORE_MUPEN64PLUSNEXT; }
  const char *rom(void) const override { return "Banjo-Tooie (USA).z64"; }
  const char *state(void) const override { return "banjotooie"; }

  dr_minigame_result_t result(unsigned index) override;
  const dr_mp_minigame_t *minigames(void) const override;

private:
  void onFrame(void) override;
  void onLoad(const DrGameData &data) override;
  void onPrepare(const DrGameData &data) override;

  unsigned computeWinners(void);
  void writePlayerIcon(unsigned slot, dr_character character);

  int m_slotToIndex[4] = { 0, 1, 2, 3 };
  int m_minigameFrames = 0;

  bool m_pointersSeen = false;
  int m_aPressDelay = 0;
  int m_aReleaseDelay = 0;
};

#endif
