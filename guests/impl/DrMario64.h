#ifndef DR_GUEST_DR_MARIO_64_H
#define DR_GUEST_DR_MARIO_64_H

#include "../DrGuestN64.h"

class DrMario64 : public DrGuestN64
{
  Q_OBJECT

public:
  DrMario64(QObject *parent = nullptr);

  const char *name() const override { return "Dr. Mario 64"; }
  dr_guest id() const override { return DR_GUEST_DRMARIO64; }
  dr_core coreId() const override { return DR_CORE_MUPEN64PLUSNEXT; }
  const char *rom() const override { return "Dr. Mario 64 (USA).z64"; }
  const char *state() const override { return "drmario64"; }

  const dr_mp_minigame_t *minigames() const override;
  dr_minigame_result_t result(unsigned index) override;
  dr_sync_validator_t syncValidator(void) override;

protected:
  void onFrame() override;
  void onLoad(const DrGameData &data) override;
  void onPrepare(const DrGameData &data) override;

private:
  void writeSettings(void);

  int m_slot_to_index[4] = { 0, 1, 2, 3 }; /* in-game player slot -> board player index, -1 = empty */
  unsigned m_winners = 0;                  /* bitmask of winning board player indices */
  bool m_finished = false;                 /* round result recorded */
  bool m_started = false;                  /* start() called once the game screen is up */
  bool m_round_live = false;               /* round running; settings no longer rewritten */

  struct
  {
    /* per in-game slot */
    int32_t character[4];  /* dm64_character */
    uint8_t think_type[4]; /* CPU AI style for the character */
    uint8_t is_cpu[4];
    uint8_t cpu_level[4];
    uint8_t team[4];
    uint8_t virus_level[4];
    uint8_t controller[4]; /* controller port driving the slot */

    int32_t gamemode;      /* dm64_gamemode, from the mini-game's scene_id */
    unsigned player_count; /* 4, or 2 for duels */
    int32_t background;    /* DM64_BACKGROUNDS entry */
    uint8_t music;
  } m_settings = {};
};

#endif
