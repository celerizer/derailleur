#include "DrGuestList.h"
#include "DrNetplay.h"
#include "DrRandom.h"

#include <QWidget>

DrGuestList::DrGuestList(QWidget *parent)
  : QStackedWidget(parent)
{
  /* Move focus to the next widget */
  connect(this, &QStackedWidget::currentChanged, this, [this](int index) {
    QWidget *w = widget(index);
    setFocusProxy(w);
    if (w)
      w->setFocus();
  });
}

void DrGuestList::add(DrGuest *guest)
{
  m_guests.append(guest);
  addWidget(guest->createWidget(this));
  connect(guest, &DrGuest::minigameFinished, this, [this, guest]() {
    if (guest == m_activeGuest)
      emit minigameFinished();
  });
}

DrGuest *DrGuestList::pickMinigame(dr_minigame_type type, dr_mic_mode mic, bool allow_no_bots,
  const dr_mp_minigame_t *&outMinigame)
{
  struct EligibleGuest
  {
    DrGuest *guest;
    QList<const dr_mp_minigame_t *> minigames;
  };
  QList<EligibleGuest> eligible;

  const bool netplay = DrNetplay::sessionActive();

  for (DrGuest *guest : m_guests)
  {
    QList<const dr_mp_minigame_t *> minigames;

    if (m_excluded.contains(guest->id()))
      continue;

    for (const dr_mp_minigame_t *mg = guest->minigames(); mg && mg->name; mg++)
    {
      if (mg->type == type && mg->minigame_id != 0xFF
          && !m_disabled.contains(dr_minigame_key(guest->id(), mg))
          && !(netplay && mg->flags.flags.no_netplay)
          && !(!allow_no_bots && mg->flags.flags.no_bots)
          && !(mic == DR_MIC_OFF && mg->flags.flags.mic)
          && !(mic == DR_MIC_ONLY && !mg->flags.flags.mic))
        minigames.append(mg);
    }
    if (!minigames.isEmpty())
      eligible.append({ guest, minigames });
  }

  if (eligible.isEmpty())
    return nullptr;

  /* Each game is equally likely, then each of its mini-games */
  const auto &picked = eligible[DrRandom::instance().next() % eligible.size()];
  outMinigame = picked.minigames[DrRandom::instance().next() % picked.minigames.size()];

  return picked.guest;
}

void DrGuestList::rerollMinigames(void)
{
  for (unsigned t = 1; t < DR_MINIGAME_SIZE; t++)
  {
    for (unsigned m = 0; m < DR_MIC_SIZE; m++)
    {
      unsigned allow_no_bots;

      for (allow_no_bots = 0; allow_no_bots < 2; allow_no_bots++)
      {
        for (DrMinigameCandidate &c : m_candidates[t][m][allow_no_bots])
        {
          const dr_mp_minigame_t *mg = nullptr;
          c.guest = pickMinigame((dr_minigame_type)t, (dr_mic_mode)m, allow_no_bots != 0, mg);
          c.minigame = mg;
        }
      }
    }
  }
  m_rolled = true;
}

const std::array<DrMinigameCandidate, 5> &DrGuestList::minigameCandidates(
  dr_minigame_type type, dr_mic_mode mic, bool allow_no_bots)
{
  /* The first query rolls the whole cache; do it here so the roll lands on the
   * host's lockstepped frame and every netplay peer stays in sync. */
  if (!m_rolled)
    rerollMinigames();

  static const std::array<DrMinigameCandidate, 5> empty = {};
  if (type <= DR_MINIGAME_INVALID || type >= DR_MINIGAME_SIZE || mic >= DR_MIC_SIZE)
    return empty;
  return m_candidates[type][mic][allow_no_bots ? 1 : 0];
}

void DrGuestList::applyFilter(const QByteArray &payload)
{
  m_disabled = dr_minigame_filter_decode(payload);
  log(DR_LOG_INFO, qPrintable(QString("minigame filter: %1 disabled").arg(m_disabled.size())));

  /* The cached candidates were rolled against the old filter, so they may now be
   * disabled (or a freshly-enabled game may be missing). Invalidate the cache
   * rather than reroll here: applyFilter arrives on an async control packet, not
   * a lockstepped frame, so rerolling now could desync the shared PRNG. Clearing
   * m_rolled defers the reroll to the next query, which happens inside the host's
   * lockstepped run() -- so every netplay peer rerolls together. */
  m_rolled = false;
}

void DrGuestList::setExcludedGuests(const QSet<dr_guest> &guests)
{
  m_excluded = guests;
  log(DR_LOG_INFO, qPrintable(QString("excluded guests: %1").arg(m_excluded.size())));
  m_rolled = false;
}

bool DrGuestList::guestHasCandidate(DrGuest *guest) const
{
  if (!m_guests.contains(guest) || m_excluded.contains(guest->id()))
    return false;

  for (const dr_mp_minigame_t *mg = guest->minigames(); mg && mg->name; mg++)
    if (mg->minigame_id != 0xFF && !m_disabled.contains(dr_minigame_key(guest->id(), mg)))
      return true;
  return false;
}

void DrGuestList::logSummary()
{
  QStringList gameNames;
  unsigned typeCounts[DR_MINIGAME_SIZE] = {};
  unsigned total = 0;

  for (DrGuest *guest : m_guests)
  {
    gameNames.append(QString::fromUtf8(guest->name()));
    for (const dr_mp_minigame_t *mg = guest->minigames(); mg && mg->name; mg++)
    {
      if (mg->type < DR_MINIGAME_SIZE)
        typeCounts[mg->type]++;
      total++;
    }
  }

  log(DR_LOG_INFO,
    qPrintable(QString("%1 game(s) loaded: %2").arg(gameNames.size()).arg(gameNames.join(", "))));

  QStringList typeParts;
  for (unsigned t = 1; t < DR_MINIGAME_SIZE; t++)
    if (typeCounts[t] > 0)
      typeParts.append(QString("%1x %2").arg(typeCounts[t]).arg(dr_minigame_type_name((dr_minigame_type)t)));

  log(DR_LOG_INFO, qPrintable(QString("%1 minigame(s): %2").arg(total).arg(typeParts.join(", "))));
}

bool DrGuestList::activateGuest(DrGuest *guest)
{
  int idx = m_guests.indexOf(guest);
  if (idx < 0)
    return false;
  m_activeGuest = guest;
  m_recent.removeAll(guest);
  m_recent.prepend(guest);
  setCurrentIndex(idx);
  return true;
}

void DrGuestList::unloadIdleGuests(unsigned keep)
{
  for (int i = 0; i < m_recent.size(); i++)
  {
    DrGuest *guest = m_recent[i];

    if (static_cast<unsigned>(i) < keep || !guest->loaded() || guest->minigameActive())
      continue;
    guest->unload();
    log(DR_LOG_INFO, qPrintable(QString("unloaded idle guest %1").arg(guest->name())));
  }
}

