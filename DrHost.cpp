#include "DrHost.h"

#include <QFileInfo>

DrHost::DrHost(QObject *parent)
  : QObject(parent)
{
  qRegisterMetaType<DrMinigameCandidate>();
  qRegisterMetaType<DrPlayerArray>();
  qRegisterMetaType<dr_minigame_type>();
}

bool DrHost::allowNoBotMinigames(void)
{
  DrPlayerArray players = {};
  unsigned humans = 0;
  unsigned i;

  if (!readPlayerSetup(players))
    return true;

  for (i = 0; i < players.size(); i++)
    if (players[i].control_type == DR_CONTROL_TYPE_HUMAN)
      humans++;

  return humans >= 2;
}

QStringList DrHost::saveFilePatterns(void) const
{
  /* The usual case: one save file named after the ROM, whatever its extension. */
  return { QFileInfo(QString::fromStdString(gamePath())).completeBaseName() + ".*" };
}
