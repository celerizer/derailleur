#include "FamilyParty.h"
#include "DrPaths.h"
#include "qdir.h"

#include <QImage>
#include <QPainter>
#include <QRetro.h>
#include <DrCommon.h>

static const char *FP30_TEXTURE_DIR = "/User/Load/Textures/RZ9EG9";

static const char *FP30_PORTRAITS[4] = {
  "tex1_64x64_cb5203a12510d830_14.png",
  "tex1_64x64_088cff0466580475_14.png",
  "tex1_64x64_460e5b9abf1afce8_14.png",
  "tex1_64x64_310e84a0ee973d2a_14.png"
};

static const dr_value_t FP30_IS_BOT[4] = {
  { 0x80289848, DR_VALUE_TYPE_S32 },
  { 0x8028989C, DR_VALUE_TYPE_S32 },
  { 0x802898F0, DR_VALUE_TYPE_S32 },
  { 0x80289944, DR_VALUE_TYPE_S32 }
};

static const dr_value_t FP30_CHARACTER[4] = {
  { 0x8028984C, DR_VALUE_TYPE_S32 },
  { 0x802898A0, DR_VALUE_TYPE_S32 },
  { 0x802898F4, DR_VALUE_TYPE_S32 },
  { 0x80289948, DR_VALUE_TYPE_S32 }
};

/* Deraileur reads this to determine the winner. Typically 1st place gets 10000 points */
static const dr_value_t FP30_SCORE[4] = {
  { 0x8028B400, DR_VALUE_TYPE_S32 },
  { 0x8028B404, DR_VALUE_TYPE_S32 },
  { 0x8028B408, DR_VALUE_TYPE_S32 },
  { 0x8028B40C, DR_VALUE_TYPE_S32 }
};

static const dr_value_t FP30_MINIGAME_TO_LOAD = { 0x8028B3A8, DR_VALUE_TYPE_S32 };

/* This value changes when the minigame starts, allowing the controls to be set */
static const dr_value_t FP30_MINIGAME_HAS_STARTED = { 0x80990694, DR_VALUE_TYPE_S32 };

/* All these adresses are for the minigame "The Bombardment Bridge", as quite a few adresses need to be written to/read in order to make it a 1v3 */
static const dr_value_t FP30_BRIDGE_READY = { 0x80384888, DR_VALUE_TYPE_S32 };
static const dr_value_t FP30_BRIDGE_FINISH = { 0x8099621C, DR_VALUE_TYPE_S32 };
static const dr_value_t FP30_BRIDGE_TIME = { 0x802B7A3C, DR_VALUE_TYPE_S32 };
static const dr_value_t FP30_BRIDGE_SCENE = { 0x8078CF64, DR_VALUE_TYPE_S32 };


static const dr_value_t FP30_MINIGAME_HAS_ENDED = { 0x80A67A20, DR_VALUE_TYPE_S32 };

/* All the characters in the gmae. They actually have human names but these are easier to remember */
typedef enum
{
  FP30_CHARACTER_BOY = 0x0,
  FP30_CHARACTER_GIRL = 0x1,
  FP30_CHARACTER_DAD = 0x2,
  FP30_CHARACTER_MOM = 0x3,
  FP30_CHARACTER_GRANDPA = 0x4,
  FP30_CHARACTER_GRANDMA = 0x5,
  FP30_CHARACTER_TEENBOY = 0x6,
  FP30_CHARACTER_SCHOOLGIRL = 0x7,
  FP30_CHARACTER_BLACKGUY = 0x8,
  FP30_CHARACTER_CROPTOP = 0x9,
  FP30_CHARACTER_DOG = 0xA,
  FP30_CHARACTER_CAT = 0xB
} fp30_character;


/**
 * This is where mini-games get defined for the dispatcher.
 * @param name The title of the mini-game, within 32 characters
 * @param type The type of mini-game, as defined in `dr_minigame_type`
 * @param minigame_id A unique identifier for the mini-game. Can technically be
 *   any value you want, as long as no mini-games share it.
 * @param scene_id Any value that might be otherwise helpful in your code for
 *   identifying or loading the mini-game later
 * @param quirks Any known emulation quirks to handle for this mini-game, as
 *   defined in `dr_emulation_quirk_t`.
 * @param flags Any further flags supported by the program, as defined in
 *   `dr_minigame_flags_t`.
 */


static const dr_mp_minigame_t FP30_MINIGAMES[] =
  {
    { "The 15-Tier Jump", DR_MINIGAME_4P, 0x00, 0, DR_WII_CONTROL(DR_WII_CONTROL_WAGGLE), DR_NO_FLAGS }, /// seems to require more intense waggling
    { "The Balance Bridge", DR_MINIGAME_4P, 0x01, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_MOTION), DR_NO_FLAGS }, /// works but awkward on the hands
    { "The Jumphang", DR_MINIGAME_4P, 0x02, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS }, /// fine but short
    { "The Wall", DR_MINIGAME_4P, 0x03, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS }, /// good
    { "The Barrel Ride", DR_MINIGAME_4P, 0x04, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS }, /// good
    { "The Pole Climb", DR_MINIGAME_4P, 0x05, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS }, /// good
    { "The Bombardment Bridge", DR_MINIGAME_1V3, 0x06, 0, DR_WII_CONTROL_SPLIT(DR_WII_CONTROL_SIDEWAYS_MOTION, DR_WII_CONTROL_SIDEWAYS_BUTTONS), DR_NO_FLAGS }, /// spent hours converting this into a 1v3
    { "The Double Flag", DR_MINIGAME_4P, 0x07, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_MOTION), DR_NO_FLAGS }, /// im bad at this but that may just be my reaction time
    { "The Cushion", DR_MINIGAME_4P, 0x08, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_MOTION), DR_NO_FLAGS }, /// good
    { "The Fly Catch", DR_MINIGAME_4P, 0x09, 0, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_NO_FLAGS }, /// good
    { "The Sky Swing", DR_MINIGAME_4P, 0x0A, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS }, /// good
    { "The Lift", DR_MINIGAME_4P, 0x0B, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS }, /// good
    { "The Vaulting Horse", DR_MINIGAME_4P, 0x0C, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS }, /// good
    { "The Barrel Throw", DR_MINIGAME_4P, 0x0D, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_MOTION), DR_NO_FLAGS },
    { "The Inner Clock", DR_MINIGAME_4P, 0x0E, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS }, /// good
    { "The Obstacle Race", DR_MINIGAME_4P, 0x0F, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS }, /// there's one section which is a bit of an issue
    { "The Log Cut", DR_MINIGAME_4P, 0x10, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS }, /// pretty sure due to how motion controls work here you can just hold a b and zr and the game plays itself
    { "The Plate Spin", DR_MINIGAME_4P, 0x11, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS }, /// similar issue to log cut but you aso have to avoid barrels so it's better
    { "The Bow and Arrow", DR_MINIGAME_4P, 0x12, 0, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_NO_FLAGS }, /// pointer minigame, shoud be fine
    { "The Hunt Attack", DR_MINIGAME_4P, 0x13, 0, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_NO_FLAGS }, /// see above
    { "The Dotted Image", DR_MINIGAME_4P, 0x14, 0, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_NO_FLAGS }, /// see above, i actually like this one
    { "The UFO Invasion", DR_MINIGAME_4P, 0x15, 0, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_NO_FLAGS }, /// see above
    { "The Manhole", DR_MINIGAME_4P, 0x16, 0, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_NO_FLAGS }, /// see above, but you also have to shake
    { "The Light", DR_MINIGAME_4P, 0x17, 0, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_NO_FLAGS }, /// see above, but you also have to shake
    { "The Hole", DR_MINIGAME_4P, 0x18, 0, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_MOTION), DR_NO_FLAGS }, /// mostly fine but i think you can get stuck
    { "The Survival Rope", DR_MINIGAME_4P, 0x19, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS }, /// good
    { "The Spark Ball", DR_MINIGAME_4P, 0x1A, 0, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_NO_FLAGS }, /// pointer minigame, shoud be fine
    { "The Handbell", DR_MINIGAME_4P, 0x1B, 0, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS }, /// should be fine, but a bit long
    { "The Revolving Maze", DR_MINIGAME_4P, 0x1C, 0, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_NO_FLAGS }, /// you have to rotate when pointing, not good
    { "The Bird Friends", DR_MINIGAME_4P, 0x1D, 0, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_NO_FLAGS }, /// the only minigame that doesn't use motion or pointer controls
    { "Test", DR_MINIGAME_2V2, 0xFF, 0, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_NO_FLAGS },

    { nullptr, DR_MINIGAME_INVALID, 0xFF, 0, DR_NO_QUIRKS, DR_NO_FLAGS },
    };

FamilyParty::FamilyParty(QObject *parent)
  : DrGuestWii("wii-fp30", (DrPaths::instance().romsDirectory() + "/Family Party - 30 Great Games (USA) (En,Fr,Es)").toStdString(), parent)
{
}

const dr_mp_minigame_t *FamilyParty::minigames(void) const
{
  return FP30_MINIGAMES;
}

static QImage fp30_fit_icon(const QString &src_path, int w, int h)
{
  QImage art(src_path);
  QImage scaled;
  QImage icon(w, h, QImage::Format_ARGB32);

  if (art.isNull())
    return QImage();
  scaled = art.scaled(w, h, Qt::KeepAspectRatio, Qt::FastTransformation);
  QPainter p(&icon);
  p.drawImage((w - scaled.width()) / 2, (h - scaled.height()) / 2, scaled);
  return icon;
}

void FamilyParty::writePortrait(unsigned slot, dr_character character)
{
  const QString dest_dir = QString::fromUtf8(core()->directories()->get(QRetroDirectories::Save)) + FP30_TEXTURE_DIR;
  QImage icon;

  if (slot >= 4)
    return;

  /* 2x of the 36x26 indicator; human and CPU variants get the same face */
  icon = fp30_fit_icon(dr_player_panel(m_hostPlatform, character), 64, 64);
  if (icon.isNull())
  {
    log(DR_LOG_WARN, qPrintable(QString("no 32px player icon for character %1")
                         .arg(static_cast<int>(character))));
    return;
  }

  QDir().mkpath(dest_dir);

  const QString dest = dest_dir + "/" + QString::fromUtf8(FP30_PORTRAITS[slot]);

  if (!icon.save(dest, "PNG"))
    log(DR_LOG_WARN, qPrintable(QString("failed to write %1").arg(dest)));

}

void FamilyParty::onBeforeBoot(const DrGameData &data)
{
  const dr_minigame_type type = m_minigame ? m_minigame->type : DR_MINIGAME_4P;

  for (unsigned i = 0; i < 4; i++) {
    if (m_players[i].team_type == DR_TEAM_TYPE_1V3_SOLO && m_players[i].control_port < 4)
      m_soloSlot = static_cast<int>(m_players[i].control_port);
  }
  for (unsigned i = 0; i < 4; i++) {
    if (type == DR_MINIGAME_1V3) {
      if (static_cast<int>(i) == m_soloSlot) {
        writePortrait(m_players[0].control_port, data.players[i].character);
      } else if (static_cast<int>(i) != 0){
        writePortrait(m_players[i].control_port, data.players[i].character);
      } else {
        writePortrait(m_players[m_soloSlot].control_port, data.players[i].character);
      }
    } else {
      writePortrait(m_players[i].control_port, data.players[i].character);
    }
  }
}

void FamilyParty::doApplyGameData(const DrGameData &data)
{
  const dr_minigame_type type = m_minigame ? m_minigame->type : DR_MINIGAME_4P;

  m_retro->loadState(state());
  m_retro->writeValue(data.minigame->minigame_id, FP30_MINIGAME_TO_LOAD);

  for (unsigned i = 0; i < 4; i++)
  {
    const unsigned slot = m_players[i].control_port;
    m_soloSlot = -1;
    int64_t character = 0;
    switch (m_players[i].character)
    {
    case DR_CHARACTER_MARIO:
      character = FP30_CHARACTER_DAD;
      break;
    case DR_CHARACTER_LUIGI:
      character = FP30_CHARACTER_TEENBOY;
      break;
    case DR_CHARACTER_PEACH:
      character = FP30_CHARACTER_MOM;
      break;
    case DR_CHARACTER_DAISY:
      character = FP30_CHARACTER_CROPTOP;
      break;
    case DR_CHARACTER_WARIO:
      character = FP30_CHARACTER_GRANDPA;
      break;
    case DR_CHARACTER_WALUIGI:
      character = FP30_CHARACTER_BLACKGUY;
      break;
    case DR_CHARACTER_YOSHI:
      character = FP30_CHARACTER_CAT;
      break;
    case DR_CHARACTER_BIRDO:
      character = FP30_CHARACTER_GRANDMA;
      break;
    case DR_CHARACTER_TOAD:
      character = FP30_CHARACTER_BOY;
      break;
    case DR_CHARACTER_DONKEY_KONG:
      character = FP30_CHARACTER_DOG;
      break;
    case DR_CHARACTER_BOO:
      character = FP30_CHARACTER_SCHOOLGIRL;
      break;
    case DR_CHARACTER_KOOPA_KID:
      character = FP30_CHARACTER_DOG;
      break;
    case DR_CHARACTER_KOOPA_KID_R:
      character = FP30_CHARACTER_CROPTOP;
      break;
    case DR_CHARACTER_KOOPA_KID_G:
      character = FP30_CHARACTER_MOM;
      break;
    case DR_CHARACTER_KOOPA_KID_B:
      character = FP30_CHARACTER_DAD;
      break;
    case DR_CHARACTER_TOADETTE:
      character = FP30_CHARACTER_GIRL;
      break;
    case DR_CHARACTER_DRY_BONES:
      character = FP30_CHARACTER_DOG;
      break;
    case DR_CHARACTER_BLOOPER:
      character = FP30_CHARACTER_GRANDMA;
      break;
    case DR_CHARACTER_HAMMER_BRO:
      character = FP30_CHARACTER_BOY;
      break;
    default:
      character = FP30_CHARACTER_BOY;
      break;
    }
    if (type == DR_MINIGAME_1V3) {
      for (unsigned i = 0; i < 4; i++) {
        if (m_players[i].team_type == DR_TEAM_TYPE_1V3_SOLO && m_players[i].control_port < 4)
          m_soloSlot = static_cast<int>(m_players[i].control_port);
      }
      if (static_cast<int>(i) == m_soloSlot) {
        m_retro->writeValue(character, FP30_CHARACTER[0]);
        if (data.players[i].control_type == DR_CONTROL_TYPE_CPU)
            m_retro->writeValue(0x04, FP30_IS_BOT[0]);
        else
          m_retro->writeValue(i, FP30_IS_BOT[0]);
      } else if (static_cast<int>(i) != 0){
        m_retro->writeValue(character, FP30_CHARACTER[slot]);
        if (data.players[i].control_type == DR_CONTROL_TYPE_CPU)
            m_retro->writeValue(0x04, FP30_IS_BOT[slot]);
        else
          m_retro->writeValue(i, FP30_IS_BOT[slot]);
      } else {
        m_retro->writeValue(character, FP30_CHARACTER[m_soloSlot]);
        if (data.players[i].control_type == DR_CONTROL_TYPE_CPU)
          m_retro->writeValue(0x04, FP30_IS_BOT[m_soloSlot]);
        else
          m_retro->writeValue(i, FP30_IS_BOT[m_soloSlot]);
      }
    } else {
        m_retro->writeValue(character, FP30_CHARACTER[slot]);
        if (data.players[i].control_type == DR_CONTROL_TYPE_CPU)
          m_retro->writeValue(0x04, FP30_IS_BOT[slot]);
    }

  }

  applyControlProfile(DR_WII_CONTROL_POINTER);

  startMinigame();
}

static const uint16_t MINIGAME_END = 0x03;

void FamilyParty::run(void)
{
  if (!memCopied)
  {
    std::memcpy(&timeOutBytes, &endFloat, sizeof(endFloat));
    memCopied = true;
  }
  if (!m_controlsApplied)
  {
    if (m_retro->readValue(&started, FP30_MINIGAME_HAS_STARTED) == DR_OK && started == 0x01)
    {
      applyControlRemap(m_minigame->quirks, m_players);
      for (unsigned i = 0; i < 4; i++) {
        m_retro->writeValue(i, FP30_CHARACTER[i]);
      }
      m_controlsApplied = true;
    }
  }
  if (m_minigame->type == DR_MINIGAME_1V3)
  {
    /* This sets the time when the announcer says "Ready". CPUs get more time since they suck at mashing */
    if (m_retro->readValue(&bridgeReady, FP30_BRIDGE_READY) == DR_OK && bridgeReady == 16842752) {
      if (m_retro->readValue(&bot, FP30_IS_BOT[0]) == DR_OK && bot == 0x04)
        timeFloat = 3000.00f;
      else
        timeFloat = 1800.00f;
      std::memcpy(&changedTimeBytes, &timeFloat, sizeof(timeFloat));
      m_retro->writeValue(changedTimeBytes, FP30_BRIDGE_TIME);
    }

    /* Assigns the corrects scores for all players when the bridge minigame finishes */
    if (m_retro->readValue(&finished, FP30_BRIDGE_FINISH) == DR_OK && finished == 0x03)
    {
      for (unsigned i = 0; i < 4; i++)
        if ((static_cast<int>(i) == 0 && m_retro->readValue(&timeOutBytes, FP30_BRIDGE_TIME) == DR_OK && timeOutBytes > 0)
            || (static_cast<int>(i) != 0 && m_retro->readValue(&timeOutBytes, FP30_BRIDGE_TIME) == DR_OK && timeOutBytes == 0))
          m_retro->writeValueForFrames(10000, FP30_SCORE[i],500);
        else
          m_retro->writeValueForFrames(1000, FP30_SCORE[i],500);

      /* FP30_BRIDGE_SCENE is set to 4 so that after to solo player finishes the game goes straight to the results screen. */
      m_retro->writeValue(0x04, FP30_BRIDGE_SCENE);
    }
  }

  /* Watch any relevant values here to determine if the mini-game has ended */
    int64_t endThing = 0;

  /* When you've determined the mini-game has ended, call `finishMinigame` */
    if (m_retro->readValue(&endThing, FP30_MINIGAME_HAS_ENDED) == DR_OK && endThing == MINIGAME_END) {
      finishMinigame();
    }
}

dr_minigame_result_t FamilyParty::minigameResult(unsigned index)
{
  dr_minigame_result_t result = { 0, 0 };
  int64_t best = 0;
  int64_t score = 0;
  const unsigned slot = m_players[index].control_port;

  if (index < 4)
  {
    for (unsigned i = 0; i < 4; i++)
      if (m_retro->readValue(&score, FP30_SCORE[i]) == DR_OK && score > best)
        best = score;
    if (m_retro->readValue(&score, FP30_SCORE[slot]) == DR_OK && score == best && best > 4500)
      result.coins = 10;
  }
  return result;
}
