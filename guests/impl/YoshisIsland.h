#ifndef DR_GUEST_YOSHIS_ISLAND_H
#define DR_GUEST_YOSHIS_ISLAND_H

#include "../DrGuestRetro.h"

class YoshisIsland : public DrGuestRetro
{
  Q_OBJECT

public:
  YoshisIsland(QObject *parent = nullptr);

  const char *name() const override { return "Yoshi's Island"; }
  dr_guest id() const override { return DR_GUEST_YOSHISISLAND; }
  dr_core coreId() const override { return DR_CORE_SNES9X; }
  const char *rom() const override { return "Super Mario World 2 - Yoshi's Island (USA) (Rev 1).sfc"; }

  const dr_mp_minigame_t *minigames() const override;
  dr_minigame_result_t result(unsigned index) override;

protected:
  void onFrame() override;
  void onLoad(const DrGameData &data) override;

private:
  int m_minigameFrames = 0;
};

#endif
