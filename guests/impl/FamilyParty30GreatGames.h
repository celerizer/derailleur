#ifndef DR_GUEST_FAMILY_PARTY_30_GREAT_GAMES_H
#define DR_GUEST_FAMILY_PARTY_30_GREAT_GAMES_H

#include "../DrGuestWii.h"

#include <QSet>

class FamilyParty30GreatGames : public DrGuestWii
{
  Q_OBJECT

public:
  FamilyParty30GreatGames(QObject *parent = nullptr);

  const char *name() const override { return "Family Party: 30 Great Games"; }
  dr_guest id() const override { return DR_GUEST_FAMILYPARTY30GREATGAMES; }
  const char *state(void) const override { return "familyparty30greatgames"; }

  const dr_mp_minigame_t *minigames() const override;
  dr_minigame_result_t result(unsigned index) override;

protected:
  void onFrame() override;
  void onLoad(const DrGameData &data) override;

private:
  /// Writes `data`'s portrait texture with `player_character`'s face in the
  /// bottom-right quadrant.
  void writePortrait(unsigned slot, dr_character character);

  void assignSlots(void);

  bool m_controlsApplied = false;
  bool m_timeSet = false;
  bool memCopied = false;
  unsigned m_indexToSlot[4] = { 0, 1, 2, 3 }; // board index -> game slot
  int64_t bot = 0x04;
  int64_t started = 0x01;
  int64_t bridgeReady = 0x16842752;
  int64_t finished = 0x03;
  float endTime;
};

#endif
