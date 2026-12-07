#ifndef DR_GUEST_LIST_H
#define DR_GUEST_LIST_H

#include "DrGuest.h"
#include "DrHost.h"
#include <QByteArray>
#include <QList>
#include <QSet>
#include <QStackedWidget>
#include <array>

class DrGuestList : public QStackedWidget, public DrMinigameSource
{
  Q_OBJECT

public:
  DrGuestList(QWidget *parent = nullptr);

  void add(DrGuest *guest);
  const QList<DrGuest *> &guests() const { return m_guests; }
  DrGuest *currentGuest() const { return m_guests.value(currentIndex()); }

  /// DrMinigameSource: the cached candidates for a type, and a full reroll. The
  /// cache is empty until the first query (see rerollMinigames), which keeps
  /// netplay peers rolling in lockstep. See DrMinigameSource for the contract.
  const std::array<DrMinigameCandidate, 5> &minigameCandidates(
    dr_minigame_type type, dr_mic_mode mic = DR_MIC_ANY, bool allow_no_bots = true) override;
  void rerollMinigames(void) override;

  DrGuest *pickMinigame(dr_minigame_type type, dr_mic_mode mic, bool allow_no_bots,
    const dr_mp_minigame_t *&outMinigame);
  bool activateGuest(DrGuest *guest);

  /// Unloads every guest's emulator except the `keep` most recently launched,
  /// to bound memory over a long game (0 unloads them all). Call between
  /// mini-games, once the board's view is up.
  void unloadIdleGuests(unsigned keep);
  void logSummary();

  /// Replaces the set of disabled mini-games from an opaque payload produced by
  /// DrMinigameFilter (see dr_minigame_filter_encode). pickMinigame skips any
  /// mini-game whose key is disabled. Must be identical across netplay peers at
  /// selection time, so it is driven by the host.
  void applyFilter(const QByteArray &payload);

  /// True if the guest has at least one selectable mini-game (minigame_id valid)
  /// that is not disabled by the current filter. Guests with none should not be
  /// loaded at all. Derived purely from the shared filter, so it is identical
  /// across netplay peers.
  bool guestHasCandidate(DrGuest *guest) const;

  /// Leaves these guests out of every pick, for games a netplay host does not own.
  void setExcludedGuests(const QSet<dr_guest> &guests);

signals:
  void minigameFinished();
  void logMessage(unsigned level, const QString &message);

private:
  void log(unsigned level, const char *message)
  {
    emit logMessage(level, QString::fromUtf8(message));
  }
  QList<DrGuest *> m_guests;
  DrGuest *m_activeGuest = nullptr;
  QList<DrGuest *> m_recent; /* launched guests, most recent first */
  QSet<dr_minigame_key_t> m_disabled; /* disabled mini-game keys, see dr_minigame_key */
  QSet<dr_guest> m_excluded;

  /* Rolled candidate cache, indexed by dr_minigame_type, dr_mic_mode, then
   * allow_no_bots. Every
   * mode is rolled up front so a board that only learns which list it wants once
   * the roulette opens can take its set without drawing from the shared PRNG
   * then -- the roulette re-stamps every couple of seconds, and a draw there
   * would reroll under the player and drift netplay peers apart. Empty
   * (m_rolled false) until the first query or reroll. */
  std::array<std::array<std::array<std::array<DrMinigameCandidate, 5>, 2>, DR_MIC_SIZE>,
    DR_MINIGAME_SIZE> m_candidates = {};
  bool m_rolled = false;
};

#endif
