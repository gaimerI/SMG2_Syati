#pragma once
#include "syati.h"

class RaceManagerLayout : public LayoutActor {
public:
  /// @brief Creates a new `RaceManagerLayout`.
  /// @param pName A pointer to the null-terminated name of the object.
  RaceManagerLayout(const char *pName);

  /// @brief Intializes the `RaceManagerLayout` while being placed into a scene.
  /// @param rIter The reference to an iterator over a `JMapInfo`.
  virtual void init(const JMapInfoIter &rIter);

  void playCountAndGo();
  void playGo();
  void playRecord(); // Note: this is very likely stripped
  void playGoal();
  void playLose();
  void playTimeUp();
  void playRank(u32);
  bool isAllAnimStopped();
  void hideRecordPane();
  void hideBestRecordPane();
  void hideAllPane();
  bool isPlayCountAnim() const;
  bool isPlayCountAndGoAnim() const;
  void setTime(u32);
  void setBestTime(u32);
};
