#ifndef DR_HOST_WII_H
#define DR_HOST_WII_H

#include "DrHostDolphin.h"
#include "../retro/DrRetroWii.h"

class DrHostWii : public DrHostDolphin
{
  Q_OBJECT

public:
  explicit DrHostWii(const QString &subdir, QObject *parent = nullptr)
    : DrHostDolphin(new DrRetroWii(subdir), parent)
  {
  }
};

#endif
