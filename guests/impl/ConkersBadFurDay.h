#ifndef DR_GUEST_CONKERS_BAD_FUR_DAY_H
#define DR_GUEST_CONKERS_BAD_FUR_DAY_H

#include "../DrGuestN64.h"

class ConkersBadFurDay : public DrGuestN64
{
  Q_OBJECT

public:
  ConkersBadFurDay(QObject *parent = nullptr);
  const char *name(void) const override { return "Conker's Bad Fur Day"; }
  dr_guest id(void) const override { return DR_GUEST_CONKERSBADFURDAY; }
  dr_core coreId(void) const override { return DR_CORE_MUPEN64PLUSNEXT; }
  const char *rom(void) const override { return "Conker's Bad Fur Day (USA).z64"; }
  const char *state(void) const override { return "conkersbadfurday"; }

  dr_minigame_result_t result(unsigned index) override;
  const dr_mp_minigame_t *minigames(void) const override;
  dr_sync_validator_t syncValidator(void) override;

private:
  void onFrame(void) override;
  void onLoad(const DrGameData &data) override;

  /* Writes the teams and the lives and time settings the game type plays under */
  void writeRules(void);

  int m_slotToIndex[4] = { 0, 1, 2, 3 };
  uint8_t m_teams[4] = { 0, 1, 2, 3 };
  unsigned m_records = 0;
  int m_minigameFrames = 0;
};

#endif
