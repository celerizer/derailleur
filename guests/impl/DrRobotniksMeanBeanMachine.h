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
  dr_minigame_result_t result(unsigned index) override;

protected:
  void onPrepare(const DrGameData &data) override;
  void onLoad(const DrGameData &data) override;
  void onFrame() override;

private:
  int m_slotToIndex[2] = {-1, -1};
  int m_winnerIndex = -1;
  int m_cpuBehaviour = -1;
  bool m_difficultyApplied = false;
};

#endif
