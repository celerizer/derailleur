#ifndef DR_GUEST_FAMILY_PARTY_H
#define DR_GUEST_FAMILY_PARTY_H

#include "../DrGuestWii.h"

#include <QSet>

class FamilyParty : public DrGuestWii
{
  Q_OBJECT

public:
  FamilyParty(QObject *parent = nullptr);

  const char *name() const override { return "Family Party: 30 Great Games"; }
  dr_guest id() const override { return DR_GUEST_FAMILYPARTY; }
  const char *state(void) const override { return "familyparty"; }

  const dr_mp_minigame_t *minigames() const override;
  dr_minigame_result_t minigameResult(unsigned index) override;

protected:
  /**
   * Any code that gets run on every frame while the guest game plays
   * Typically here, you will watch for the mini-game to end, and cache results
   * data is the game runs if needed.
   */
  void run() override;
  void onBeforeBoot(const DrGameData &data) override;
  void doApplyGameData(const DrGameData &data) override;

private:
  // /// Picks each player's game slot and team. Duelists go in slots 0 and 1.
  // void assignSlots(void);

  // /// Writes our players into the game's player table.
  // void writePlayers(void);

  // int m_minigameFrames = 0;
  // bool m_finishScheduled = false;
  // bool m_moduleSeen = false;
  // /// Frames left before the deferred netplay hard resync; 0 = none pending.
  // int m_resyncCountdown = 0;
  // /// Game slot for each board player, from assignSlots()
  // unsigned m_slotOf[4] = { 0, 1, 2, 3 };
  /// Writes `data`'s portrait texture with `player_character`'s face in the
  /// bottom-right quadrant.
  void writePortrait(unsigned slot, dr_character character);
  bool m_controlsApplied = false;
  bool m_timeSet = false;
  bool memCopied = false;
  int m_soloSlot = -1;
  int m_minigameFrames = 0;
  int64_t bot = 0x04;
  int64_t started = 0x01;
  int64_t bridgeReady = 0x16842752;
  float timeFloat = 7200.00f;
  float endFloat = 0.00f;
  int64_t finished = 0x03;
  int64_t changedTimeBytes;
  int64_t timeOutBytes;
};

#endif
