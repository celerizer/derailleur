#ifndef DR_HOST_GCN_H
#define DR_HOST_GCN_H

#include "DrHostDolphin.h"
#include "../retro/DrRetroGcn.h"

class DrHostGcn : public DrHostDolphin
{
  Q_OBJECT

public:
  explicit DrHostGcn(const QString &subdir, QObject *parent = nullptr)
    : DrHostDolphin(new DrRetroGcn(subdir), parent)
  {
  }
};

#endif
