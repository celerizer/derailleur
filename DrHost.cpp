#include "DrHost.h"
#include "DrRandom.h"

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

void DrHost::setCanonicalPlacements(DrPlayerArray &players, const signed scores[4])
{
  unsigned i, j;

  for (i = 0; i < players.size(); i++)
  {
    unsigned ahead = 0;

    for (j = 0; j < players.size(); j++)
      if (scores[j] > scores[i])
        ahead++;
    players[i].placement_canonical = static_cast<dr_placement>(DR_PLACEMENT_1ST + ahead);
  }
}

void DrHost::requestMinigame(const DrMinigameCandidate &candidate, DrPlayerArray players)
{
  unsigned next_place = DR_PLACEMENT_1ST;
  unsigned place, i;

  for (place = DR_PLACEMENT_1ST; place < DR_PLACEMENT_SIZE; place++)
  {
    unsigned tied[4];
    unsigned tied_count = 0;

    for (i = 0; i < players.size(); i++)
      if (players[i].placement_canonical == static_cast<dr_placement>(place))
        tied[tied_count++] = i;

    /* Shuffle the tied players; no draws are taken without a tie */
    for (i = tied_count; i > 1; i--)
    {
      const unsigned pick = static_cast<unsigned>(DrRandom::instance().next()) % i;
      const unsigned swap = tied[i - 1];

      tied[i - 1] = tied[pick];
      tied[pick] = swap;
    }

    for (i = 0; i < tied_count; i++)
      players[tied[i]].placement_unique = static_cast<dr_placement>(next_place++);
  }

  emit minigameRequested(candidate, players);
}

QStringList DrHost::saveFilePatterns(void) const
{
  /* The usual case: one save file named after the ROM, whatever its extension. */
  return { QFileInfo(QString::fromStdString(gamePath())).completeBaseName() + ".*" };
}
