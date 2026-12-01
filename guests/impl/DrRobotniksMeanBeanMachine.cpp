#include "DrRobotniksMeanBeanMachine.h"
#include "DrRandom.h"
#include <QRetro.h>


// u8 1P Vs. 2P menu selections
static const dr_value_t DRMBM_LEVELINDEX[2] = {
  { 0xE1E6, DR_VALUE_TYPE_U8 },
  { 0xE366, DR_VALUE_TYPE_U8 }
};

// u8 Level Selection State
static const dr_value_t DRMBM_SELECTSTATE = { 0xE1E9, DR_VALUE_TYPE_U8 };

static const dr_value_t DRMBM_SELECT[2] = {
  { 0xE1C4, DR_VALUE_TYPE_U16 },
  { 0xE344, DR_VALUE_TYPE_U16 }
};

// u8 Timers
static const dr_value_t DRMBM_TIMER[2] = {
  { 0xE1E8, DR_VALUE_TYPE_U16 },
  { 0xE368, DR_VALUE_TYPE_U16 },
  };

// u8 State
static const dr_value_t DRMBM_STATE = {0xA5B, DR_VALUE_TYPE_U8};

// u8 Results screen
static const dr_value_t DRMBM_RESULTS = {0xA54, DR_VALUE_TYPE_U8};

// u8 Scores
static const dr_value_t DRMBM_WINS[2] = {
  {0x129, DR_VALUE_TYPE_U8},
  {0x128, DR_VALUE_TYPE_U8}
};

// u8 Restart match
static const dr_value_t DRMBM_RESTART = {0xA3A, DR_VALUE_TYPE_U8};

// u8 End Match Screen
static const dr_value_t DRMBM_ENDSCREEN = {0xA3B, DR_VALUE_TYPE_U8};


// u16 RNG seed
static const dr_value_t DRMBM_SEED = {0x1116, DR_VALUE_TYPE_U16};

static const dr_mp_minigame_t DRROBOTNIKSMEANBEANMACHINE_MINIGAMES[] = {
  { "Mean Bean: 3 Wins (Easiest)", DR_MINIGAME_DUEL, 0x00, 0xFF, DR_NO_QUIRKS, DR_FLAG_NO_BOTS },
  { "Mean Bean: 3 Wins (Easy)", DR_MINIGAME_DUEL, 0x01, 0xFF, DR_NO_QUIRKS, DR_FLAG_NO_BOTS },
  { "Mean Bean: 3 Wins (Normal)", DR_MINIGAME_DUEL, 0x02, 0xFF, DR_NO_QUIRKS, DR_FLAG_NO_BOTS },
  { "Mean Bean: 3 Wins (Hard)", DR_MINIGAME_DUEL, 0x03, 0xFF, DR_NO_QUIRKS, DR_FLAG_NO_BOTS },
  { "Mean Bean: 3 Wins (Hardest)", DR_MINIGAME_DUEL, 0x04, 0xFF, DR_NO_QUIRKS, DR_FLAG_NO_BOTS },
  { "Mean Bean: 5 Wins (Random)", DR_MINIGAME_DUEL, 0x05, 0xEE, DR_NO_QUIRKS, DR_FLAG_NO_BOTS },
  { nullptr, DR_MINIGAME_INVALID, 0xFF, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
  };

DrRobotniksMeanBeanMachine::DrRobotniksMeanBeanMachine(QObject *parent)
  : DrGuestMD(parent)
{
  m_retro->init(coreId(), rom());
  core()->setBilinearFilter(false);
  core()->setIntegerScaling(true);
}


const dr_mp_minigame_t *DrRobotniksMeanBeanMachine::minigames(void) const
{
  return DRROBOTNIKSMEANBEANMACHINE_MINIGAMES;
}

void DrRobotniksMeanBeanMachine::onBeforeBoot(const DrGameData &data)
{
  m_guestState = -1;
  for (unsigned i = 0; i < 2; i++)
  {
    m_slottoIndex[i] = i;
  }
}

void DrRobotniksMeanBeanMachine::doApplyGameData(const DrGameData &data)
{
  m_retro->loadState(state());

  /* Write a random shared seed into the game's seed table */
  const uint16_t seed = static_cast<uint16_t>(DrRandom::instance().next() % 0xFFFF);
  m_retro->writeValue(seed, DRMBM_SEED);

  unsigned slot = 0;

  core()->input()->clearPortRoutes();
  for (unsigned i = 0; i < 4 && slot < 2; i++)
  {
    if (!dr_team_type_participates(m_players[i].team_type))
      continue;
    m_slottoIndex[slot] = static_cast<int>(i);

    if (m_players[i].control_port < DR_CONTROL_PORT_SIZE)
      core()->input()->setPortRoute(slot,
        static_cast<int>(m_players[i].control_port));

    slot++;
  }

}



void DrRobotniksMeanBeanMachine::run(void)
{

  /* Don't read the values until the game is loaded, so it reads the values properly */
  if (m_retro->booting())
    return;

  int64_t state, results, levelselect_val;

  m_retro->readValue(&state, DRMBM_STATE);
  m_retro->readValue(&results, DRMBM_RESULTS);
  m_retro->readValue(&levelselect_val, DRMBM_SELECTSTATE);

  if (state == 0x04 && !m_minigameActive)
    startMinigame();

  /* Set difficulty by minigame id */
  int8_t difficulty = m_minigame->minigame_id;
  int16_t wintarget = 3;

  if (m_minigame->scene_id == 0xEE)
    wintarget = 5;

  if (levelselect_val == 0x01 && m_guestState != 1) {

    for (unsigned i = 0; i < 2; i++) {
      /* Randomize difficulty */
      if (m_minigame->scene_id == 0xEE) {
        difficulty = static_cast<int8_t>(DrRandom::instance().next() % 0x5);
      }

      m_retro->writeValueForFrames(difficulty, DRMBM_LEVELINDEX[i], 40);

      /* Assign this as selected */
      m_retro->writeValue(0x2E41, DRMBM_SELECT[i]);

      /* Mean Bean Machine uses a timer before it can begin the match,
      reduce it, but not too much to give the player a chance to see what difficulty they have */
      m_retro->writeValue(0x5000, DRMBM_TIMER[i]);
    }
    m_guestState = 1;
  }


  if (results == 0x56 && !finishPending()) {
    int64_t score[2] = {};
    int16_t best = -1;

    for (unsigned i = 0; i < 2; i++) {
      m_retro->readValue(&score[i], DRMBM_WINS[i]);

      if (score[i] > best)
        best = score[i];
    }

    for (unsigned i = 0; i < 2; i++) {
      if (score[i] == best)
        m_winnerIndex = m_slottoIndex[i];
    }

    if (best >= wintarget) {
      finishMinigameInFrames(150);
    } else {
      /* Restart the match until the win condition is matched with wintarget */
      m_retro->writeValue(0, DRMBM_ENDSCREEN);
      m_retro->writeValue(0, DRMBM_RESTART);
      m_guestState = 0;
    }
  }
}

dr_minigame_result_t DrRobotniksMeanBeanMachine::minigameResult(unsigned index)
{
  dr_minigame_result_t result = { 0, 0 };

  if ((int)index == m_winnerIndex) {
    result.coins = 10;
  }

  return result;
}
