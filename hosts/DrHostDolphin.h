#ifndef DR_HOST_DOLPHIN_H
#define DR_HOST_DOLPHIN_H

#include "DrHostRetro.h"
#include "../retro/DrRetroDolphin.h"

/// Base for a host running in its own Dolphin instance. Use DrHostGcn or
/// DrHostWii rather than this directly.
class DrHostDolphin : public DrHostRetro
{
  Q_OBJECT

public:
  /// Takes ownership of `retro`, whose subdir names the instance's memory arena.
  /// It must differ from every guest's, since they share the process.
  explicit DrHostDolphin(DrRetroDolphin *retro, QObject *parent = nullptr);

  dr_host_platform platform(void) const override { return DR_HOST_PLATFORM_GCWII; }

protected:
  /// Extra core options set when the library opens. Terminated by a null key.
  void setOptions(const dr_core_option_t *options) { m_dolphin->setOptions(options); }

private:
  DrRetroDolphin *m_dolphin = nullptr;
};

#endif
