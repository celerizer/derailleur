#ifndef DR_GUEST_IMAGINE_PARTY_BABYZ_H
#define DR_GUEST_IMAGINE_PARTY_BABYZ_H

#include "../DrGuestWii.h"

class ImaginePartyBabyz : public DrGuestWii
{
  Q_OBJECT

public:
  ImaginePartyBabyz(QObject *parent = nullptr);

  const char *name(void) const override { return "Imagine: Party Babyz"; }
  dr_guest id(void) const override { return DR_GUEST_IMAGINEPARTYBABYZ; }
  const char *state(void) const override { return "imaginepartybabyz"; }

  const dr_mp_minigame_t *minigames(void) const override;
  dr_minigame_result_t result(unsigned index) override;

protected:
  void onFrame(void) override;
  void onPrepare(const DrGameData &data) override;
  void onLoad(const DrGameData &data) override;

private:
  /// Writes each playing character's outfit texture, with the host's art on the shirt front
  void writeOutfitTextures(void);

  unsigned m_slotToPlayer[4] = { 0, 1, 2, 3 };
};

#endif
