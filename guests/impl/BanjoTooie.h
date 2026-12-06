#ifndef DR_GUEST_BANJO_TOOIE_H
#define DR_GUEST_BANJO_TOOIE_H

#include "../DrGuestN64.h"

class BanjoTooie : public DrGuestN64
{
  Q_OBJECT

public:
  BanjoTooie(QObject *parent = nullptr);
  const char *name() const override { return "Banjo-Tooie"; }
  dr_guest id() const override { return DR_GUEST_BANJOTOOIE; }
  dr_core coreId() const override { return DR_CORE_MUPEN64PLUSNEXT; }
  const char *rom() const override { return "Banjo-Tooie (USA).z64"; }
  const char *state() const override { return "banjotooie"; }

  dr_minigame_result_t result(unsigned index) override;
  const dr_mp_minigame_t *minigames() const override;

private:
  void onFrame() override;
  void onLoad(const DrGameData &data) override;
  void onPrepare(const DrGameData &data) override;

  /// Reads the per-player scores and returns a bitmask of the winning player(s)
  /// (most points; ties share the win).
  unsigned computeWinners();

  /// Writes the assigned character's icon into the given in-game slot's hires
  /// texture (the two kickball mini-games' player indicators).
  void writePlayerIcon(unsigned slot, dr_character character);

  int m_slotToIndex[4] = { 0, 1, 2, 3 }; // in-game slot (controller port) -> board index
  int m_minigameFrames = 0;

  bool m_stateLoaded = false;   // state has loaded; only then watch the heap pointers

  /// The heap pointers have been seen non-null at least once; only after that
  /// does them going null mean the mini-game finished (see onFrame).
  bool m_pointersSeen = false;
  int m_aPressDelay = 0;   // frames after the write before forcing the P1 A press
  int m_aReleaseDelay = 0; // frames to hold the forced P1 A press before releasing
};

#endif
