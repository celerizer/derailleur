#ifndef DR_GUEST_DRROBOTNIKSMEANBEANMACHINE_GUEST_H
#define DR_GUEST_DRROBOTNIKSMEANBEANMACHINE_GUEST_H

#include "../DrGuestMD.h"

class DrRobotniksMeanBeanMachine : public DrGuestMD
{
  Q_OBJECT

public:
  DrRobotniksMeanBeanMachine(QObject *parent = nullptr);

  const char *name() const override { return "Dr. Robotnik's Mean Bean Machine"; }
  dr_guest id() const override { return DR_GUEST_DRROBOTNIKSMEANBEANMACHINE; }
  dr_core coreId() const override { return DR_CORE_GENESISPLUSGX; }
  const char *rom() const override { return "Dr. Robotnik's Mean Bean Machine (USA).md"; }
  const char *state() const override { return "drrobotniksmeanbeanmachine"; }

  const dr_mp_minigame_t *minigames() const override;
  dr_minigame_result_t minigameResult(unsigned index) override;

protected:
  void onBeforeBoot(const DrGameData &data) override;
  void doApplyGameData(const DrGameData &data) override;
  void run() override;

  void nameBuilder(int slot);

private:
  int m_slotToIndex[2] = {-1, -1};
  int m_winnerIndex = -1;
  int m_guestState = -1;
};

#endif
