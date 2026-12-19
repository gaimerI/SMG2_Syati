#include "..\include\SyatiObject.h"
#include "..\include\PrizeRing.h"
#include "Game/Map/StartCountdownLayout.h"
#include "Game/Util/JMapUtil.h"

#define GET_NERVE(cls, nerve) (&Nrv##cls::nerve::sInstance)

extern "C" {
void __kAutoMap_800542c0(LiveActor *, s32, f32 *);
}

namespace {
const char *cBckForRipple[] = {"WaitReverse", "Talk",    "StartWait",
                               "StartTalk",   "Delight", nullptr};

static const Vec sMarioMoveLocalOffsetRing = {6.0f, -33.0f, -776.0f};
static const Vec sMarioMoveLocalOffsetDeepSea = {6.0f, -176.0f, -590.0f};

static const Vec sTalkOffset = {16.0f, 192.0f, -300.0f};
static const Vec sTalkOffsetOnShore = {61.0f, 384.0f, 250.0f};
static const Vec sTalkOffsetDeepSea = {47.0f, 179.0f, -300.0f};
static const Vec sTalkOffsetDelightDeepSea = {152.0f, 240.0f, 250.0f};

const char *const cBckForTurnSplash[] = {"Turn", "TurnReverse", nullptr};
const char *const cBckForTurn[] = {"Turn", "TurnReverse", nullptr};
}; // namespace

namespace NrvSyati {
FULL_NERVE(SyatiWait, Syati, Wait);
FULL_NERVE(SyatiFadeoutStartEvent, Syati, FadeoutBeforeTalk);
FULL_NERVE(SyatiWaitBlankStartEvent, Syati, WaitBlank);
FULL_NERVE(SyatiFadeinStartEvent, Syati, FadeinBeforeTalk);
FULL_NERVE(SyatiTalkStartMission, Syati, TalkStartMission);
FULL_NERVE(SyatiReadyToStart, Syati, ReadyToStart);
FULL_NERVE(SyatiCountDown, Syati, CountDown);
FULL_NERVE(SyatiSwim, Syati, Swim);
FULL_NERVE(SyatiEmitRing, Syati, EmitRing);
FULL_NERVE(SyatiWaitStarAppeared, Syati, WaitStarAppeared);
FULL_NERVE(SyatiReachToEnd, Syati, ReachToEnd);
FULL_NERVE(SyatiWaitAllRingDisappear, Syati, WaitAllRingDisappear);
FULL_NERVE(SyatiFadeoutRetryEvent, Syati, FadeoutBeforeTalk);
FULL_NERVE(SyatiWaitBlankRetryEvent, Syati, WaitBlank);
FULL_NERVE(SyatiFadeinRetryEvent, Syati, FadeinBeforeTalk);
FULL_NERVE(SyatiTalkRetryMission, Syati, TalkRetryMission);
FULL_NERVE(SyatiForceKill, Syati, ForceKill);
FULL_NERVE(SyatiHideOnShore, Syati, HideOnShore);
FULL_NERVE(SyatiWaitOnShore, Syati, WaitOnShore);
FULL_NERVE(SyatiWaitTalkNormal, Syati, WaitTalkNormal);
FULL_NERVE(SyatiTalkNormal, Syati, TalkNormal);
FULL_NERVE(SyatiWaitDemoStart, Syati, Start);
}; // namespace NrvSyati

Syati::Syati(const char *pName)
    : LiveActor(pName), mClippingRange(), mClippingVec(0.0f, 0.0f, 0.0f),
      mTalkMessageCtrl(), mActorCameraInfo(), mHideOnShoreMode(-1),
      mPlayerPoseSetterInWater(), mBlinkTimer(0xF0), mJointControlDelegator(),
      mRaceManagerLayout(), mPrizeRingGroup(), mNumRings(5), mStarSpawnType(-1),
      mSwimMode(-1), mPrizeRingLife(-1), mPrizeRingCount(),
      mCurrentRailPointNo(-1), mStarId(-1) {
  _8C.set(0.0f, 0.0f, 0.0f, 1.0f);
  mMarioMoveLocalOffsetVec.zero();
  mBalloonFollowMtx.identity();
  mPrizeRingGroup = new LiveActorGroup("リング保持", 5);
}

void Syati::init(const JMapInfoIter &rIter) {
  MR::initDefaultPos(this, rIter);
  MR::useStageSwitchReadA(this, rIter);
  MR::getJMapInfoArg2NoInit(rIter, &mSwimMode);
  initPose();
  initModelManagerWithAnm("Syati", nullptr, nullptr, false);
  mJointControlDelegator = MR::createJointDelegatorWithNullChildFunc(
      this, &Syati::calcHeadJoint, "Head");
  const char *pObjectName = "";
  MR::getObjectName(&pObjectName, rIter);

  if (MR::isEqualString(pObjectName, "Syati")) {
    initRings(rIter);
    MR::getJMapInfoArg4NoInit(rIter, &mStarId);
    if (mStarId > 0)
      MR::declarePowerStar(this, mStarId);
    initRailRider(rIter);
    MR::moveCoordAndTransToRailPoint(this, 0);
    mRaceManagerLayout = new StartCountdownLayout();
    mRaceManagerLayout->init(rIter);
  }

  initTalking(rIter);
  MR::connectToSceneNoSilhouettedMapObj(this);
  initHitSensor(3);
  MR::addHitSensorAtJoint(this, "head", "Jaw", ATYPE_ENEMY_SIMPLE, 4, 200.0f,
                          TVec3f(0.0f, -60.0f, 0.0f));
  MR::addHitSensor(this, "body", ATYPE_ENEMY_SIMPLE, 4, 230.0f,
                   TVec3f(0.0f, 0.0f, 0.0f));
  MR::addHitSensorAtJoint(this, "tail", "Spin2", ATYPE_ENEMY_SIMPLE, 4, 150.0f,
                          TVec3f(0.0f, 0.0f, 0.0f));
  MR::calcModelBoundingRadius(&mClippingRange, this);
  MR::setClippingTypeSphere(this, mClippingRange);
  MR::validateClipping(this);
  initEffectKeeper(1, nullptr, nullptr);

  // if (mSwimMode) {
  //   MR::initEffectSyncBck(this, "Ripple", ::cBckForRipple);
  //   MR::initEffectSyncBck(this, "TurnSplash", ::cBckForTurnSplash);
  // } else {
  //   MR::initEffectSyncBck(this, "Turn", ::cBckForTurn);
  // }

  MR::initShadowVolumeFlatModel(this, "ShadowVolumeOval", getBaseMtx());
  MR::setShadowDropLength(this, nullptr, 2000.0f);
  MR::onCalcShadowOneTime(this, nullptr);
  MR::calcGravity(this);
  initSound(8, "Syati", &mTranslation, false);

  if (MR::isExistRail(this)) {
    initNerve(GET_NERVE(Syati, SyatiWait), 0);
  } else {
    initNerve(GET_NERVE(Syati, SyatiHideOnShore), 0);
  }

  makeActorAppeared();
}

void Syati::exeWait() {
  if (MR::isFirstStep(this)) {
    const char *pStr = mSwimMode == 0 ? "WaitDeepSea" : "WaitReverse";

    MR::startBck(this, pStr, nullptr);
    MR::startBtk(this, pStr);
    MR::startBva(this, "Open");
  }

  if (MR::isOnSwitchA(this)) {
    MR::requestStartDemoMarioPuppetable(
        this, "開始デモ", GET_NERVE(Syati, SyatiFadeoutStartEvent),
        GET_NERVE(Syati, SyatiWaitDemoStart));
  }
}

void Syati::exeFadeoutBeforeTalk() {
  if (MR::isFirstStep(this)) {
    MR::closeWipeFade(-1);
    return;
  }

  if (!MR::isWipeActive()) {
    if (isNerve(GET_NERVE(Syati, SyatiFadeoutStartEvent))) {
      setNerve(GET_NERVE(Syati, SyatiWaitBlankStartEvent));
    } else {
      setNerve(GET_NERVE(Syati, SyatiWaitBlankRetryEvent));
    }
  }
}

void Syati::exeWaitBlank() {
  if (MR::isFirstStep(this)) {
    mMarioMoveLocalOffsetVec.set(mSwimMode == 0 ? ::sMarioMoveLocalOffsetDeepSea
                                                : ::sMarioMoveLocalOffsetRing);
    mPlayerPoseSetterInWater->_1C = 0;
    mPlayerPoseSetterInWater->update();

    MR::tryPlayerKillTakingActor();
    MR::startBckPlayer("SwimWait", nullptr);
    MR::makeQuatFromRotate(&_8C, this);
  }

  if (MR::isStep(this, 0x1E)) {
    if (isNerve(GET_NERVE(Syati, SyatiWaitBlankStartEvent))) {
      setNerve(GET_NERVE(Syati, SyatiFadeinStartEvent));
    } else {
      setNerve(GET_NERVE(Syati, SyatiFadeinRetryEvent));
    }
  }
}

void PlayerPoseSetterInWater::update() {
  _1C++;
  _1C = (_1C + 90) % 90;

  f32 pitching = MR::cos((_1C / 90.0f) * TWO_PI);

  TPos3f syatiMtx;
  syatiMtx.setQuat(_C);
  syatiMtx.setTrans(_0);

  TVec3f offsetPos;
  offsetPos.zero();
  if (_20 != nullptr) {
    offsetPos.set(*_20);
  }

  syatiMtx.mult(offsetPos, offsetPos);

  TVec3f forward = _0;
  TVec3f syatiUp;
  syatiMtx.getYDir(syatiUp);
  syatiUp.scale(450.0f);
  forward.add(syatiUp);
  forward.sub(offsetPos);

  TVec3f offset;
  offset.zero();

  TPos3f baseMtx;
  const TVec3f &pos = offsetPos + offset;
  MR::makeMtxUpFrontPos(&baseMtx, forward, *MR::getPlayerGravity(), pos);
  MR::setPlayerBaseMtx(baseMtx);
}

void Syati::exeFadeinBeforeTalk() {
  if (MR::isFirstStep(this)) {
    MR::openWipeFade(-1);
    MR::startMultiActorCameraTargetSelf(this, mActorCameraInfo, "会話", 0);
    MR::startBck(this, "Talk", nullptr);
    MR::startBtk(this, "Talk");

    // tf would this be used for
    // if (isNerve(GET_NERVE(Syati, SyatiFadeinRetryEvent)) &&
    //     MR::isEqualStageName("OceanPhantomCaveGalaxy") &&
    //     !MR::isPlayingStageBgmName("STM_GALAXY_05")) {
    //   MR::stopStageBGM(0x3C);
    // }
  }

  mPlayerPoseSetterInWater->update();

  if (!MR::isWipeActive()) {
    if (isNerve(GET_NERVE(Syati, SyatiFadeinStartEvent))) {
      setNerve(GET_NERVE(Syati, SyatiTalkStartMission));
    } else {
      setNerve(GET_NERVE(Syati, SyatiTalkRetryMission));
    }
  }
}

void Syati::exeTalkStartMission() {
  if (MR::isFirstStep(this)) {
    setupBalloonFollowMtx(
        TVec3f(mSwimMode == 0 ? ::sTalkOffsetDeepSea : ::sTalkOffset));
  }

  updateBlink();
  mPlayerPoseSetterInWater->update();

  if (MR::tryTalkForceWithoutDemoMarioPuppetableAtEnd(mTalkMessageCtrl)) {
    MR::endMultiActorCamera(this, mActorCameraInfo, "会話", false, 0);
    setNerve(GET_NERVE(Syati, SyatiReadyToStart));
  }
}

void Syati::exeReadyToStart() {
  if (MR::isFirstStep(this)) {
    MR::invalidateClipping(this);
    resetScore();
    MR::requestMovementOn(mRaceManagerLayout);
    MR::startMultiActorCameraTargetSelf(this, mActorCameraInfo, "開始デモ", 0);
    MR::startBck(this, "TurnReverse", nullptr);
    MR::startBtk(this, "Normal");
    MR::startBva(this, "Open");
    MR::startSound(this, "SE_SM_SYATI_TURN");
    MR::startBckPlayer("SwimWait", nullptr);
    MR::onCalcShadow(this, nullptr);
  }

  mPlayerPoseSetterInWater->update();

  if (MR::isBckStopped(this)) {
    setNerve(GET_NERVE(Syati, SyatiCountDown));
  }
}

void Syati::exeCountDown() {
  if (MR::isFirstStep(this)) {
    MR::startBck(this, "Swim", nullptr);
    mRaceManagerLayout->appear();
  }

  if (getNerveStep() % 0x3C == 0) {
    MR::startSystemSE("SE_SY_RACE_COUNT_DOWN", -1, -1);
  }

  MR::setBckRate(this, 0.5f);
  updateSwimCommon();
  mPlayerPoseSetterInWater->update();

  if (mRaceManagerLayout->isStart()) {
    MR::endDemo(this, "開始デモ");
    MR::endMultiActorCamera(this, mActorCameraInfo, "開始デモ", true, 0);
    MR::startSystemSE("SE_SY_RACE_START", -1, -1);
    setNerve(GET_NERVE(Syati, SyatiSwim));
  }
}

void Syati::exeSwim() {
  if (MR::isFirstStep(this)) {
    MR::startBck(this, "Swim", nullptr);
  }

  MR::setBckRate(this, 0.5);
  updateSwimCommon();

  if (isReadyToEmitRing()) {
    setNerve(GET_NERVE(Syati, SyatiEmitRing));
  } else if (MR::isRailReachedGoal(this)) {
    setNerve(GET_NERVE(Syati, SyatiReachToEnd));
  }
}

void Syati::exeEmitRing() {
  if (MR::isFirstStep(this)) {
    MR::startBck(this, "Screw", nullptr);
    MR::startSound(this, "SE_SM_SYATI_ROLL");
    emitRing();
  }

  updateSwimCommon();

  if (isReadyToEmitRing()) {
    setNerve(GET_NERVE(Syati, SyatiEmitRing));
  } else if (MR::isBckStopped(this)) {
    setNerve(GET_NERVE(Syati, SyatiSwim));
  }
}

void Syati::exeWaitStarAppeared() {
  if (MR::isFirstStep(this)) {
    MR::invalidateClipping(this);
    MR::startBckWithInterpole(this, "Star", 0);
    MR::startBtk(this, "Normal");
    calcAnim();

    TVec3f starPosition;
    MR::copyJointPos(this, "Head", &starPosition);
    if (mStarId > 0)
      MR::requestAppearPowerStar(this, mStarId, starPosition);
  }

  if (MR::isGreaterStep(this, 1) && MR::isStageStatePowerStarAppeared()) {
    kill();
  }
}

void Syati::exeReachToEnd() {
  if (MR::isFirstStep(this)) {
    MR::startBck(this, "Turn", nullptr);
  }

  if (MR::isBckStopped(this)) {
    setNerve(GET_NERVE(Syati, SyatiWaitAllRingDisappear));
  }
}

void Syati::exeWaitAllRingDisappear() {
  if (MR::isFirstStep(this)) {
    const char *pStr = mSwimMode == 0 ? "WaitDeepSea" : "WaitReverse";

    MR::startBck(this, pStr, nullptr);
    MR::startBtk(this, pStr);
    MR::resetNode(mTalkMessageCtrl);
    MR::forwardNode(mTalkMessageCtrl);
  }

  if (mPrizeRingGroup->getLivingActorNum() == 0 &&
      mPrizeRingCount != mNumRings) {
    MR::requestStartDemoMarioPuppetable(
        this, "再挑戦デモ", GET_NERVE(Syati, SyatiFadeoutRetryEvent),
        GET_NERVE(Syati, SyatiWaitDemoStart));
  }
}

void Syati::exeTalkRetryMission() {
  if (MR::isFirstStep(this)) {
    setupBalloonFollowMtx(
        TVec3f(mSwimMode == 0 ? ::sTalkOffsetDeepSea : ::sTalkOffset));
    MR::startBck(this, "Failure", nullptr);
    MR::startBtk(this, "Failure");

    if (MR::isEqualStageName("OceanPhantomCaveGalaxy") &&
        !MR::isPlayingStageBgmName("STM_GALAXY_05")) {
      MR::startStageBGM("MBGM_GALAXY_05", false);
    }
  }

  mPlayerPoseSetterInWater->update();
  updateBlink();

  if (MR::tryTalkForceWithoutDemoMarioPuppetableAtEnd(mTalkMessageCtrl)) {
    MR::endDemo(this, "再挑戦デモ");
    MR::endMultiActorCamera(this, mActorCameraInfo, "会話", true, 0);
    setNerve(GET_NERVE(Syati, SyatiForceKill));
  }
}

void Syati::exeForceKill() {
  if (MR::isFirstStep(this)) {
    MarioAccess::forceKill(1, 0);
  }
}

void Syati::exeHideOnShore() {
  if (MR::isFirstStep(this)) {
    MR::hideModel(this);
    MR::invalidateHitSensors(this);
    MR::setDistanceToTalk(mTalkMessageCtrl, 700.0f);

    const Vec *pVec =
        mSwimMode == 0 ? &::sTalkOffsetDelightDeepSea : &::sTalkOffsetOnShore;

    setupBalloonFollowMtx(TVec3f(*pVec));
  }

  switch (mHideOnShoreMode) {
  case 0:
    if (MR::isStageStatePowerStarAppeared()) {
      setNerve(GET_NERVE(Syati, SyatiWaitOnShore));
    }
    break;
  case 1:
    setNerve(GET_NERVE(Syati, SyatiWaitTalkNormal));
    break;
  }
}

void Syati::exeWaitOnShore() {
  if (MR::isFirstStep(this)) {
    MR::showModel(this);
    MR::validateHitSensors(this);
    const char *pStr = mSwimMode == 0 ? "DelightDeepSea" : "Delight";

    MR::startBck(this, pStr, nullptr);
    MR::startBtk(this, pStr);
    MR::startBva(this, "Open");
    MR::onCalcShadowOneTime(this, nullptr);
  }

  updateBlink();
  MR::tryTalkNearPlayer(mTalkMessageCtrl);
}

void Syati::exeWaitTalkNormal() {
  if (MR::isFirstStep(this)) {
    MR::showModel(this);
    MR::validateHitSensors(this);
    MR::startBckWithInterpole(this, "StartWait", 0xF);
    MR::startBtk(this, "StartWait");
    MR::startBva(this, "Open");
  }

  updateBlink();
  MR::tryTalkNearPlayer(mTalkMessageCtrl);

  if (MR::isNearPlayer(mTalkMessageCtrl, -1.0f)) {
    setNerve(GET_NERVE(Syati, SyatiTalkNormal));
  }
}

void Syati::exeTalkNormal() {
  if (MR::isFirstStep(this)) {
    MR::startBckWithInterpole(this, "StartTalk", 0xF);
    MR::startBtk(this, "StartTalk");
  }

  updateBlink();
  MR::tryTalkNearPlayer(mTalkMessageCtrl);

  if (!MR::isNearPlayer(mTalkMessageCtrl, -1.0f)) {
    setNerve(GET_NERVE(Syati, SyatiWaitTalkNormal));
  }
}

void Syati::exeStart() {}

void Syati::initRings(const JMapInfoIter &rIter) {
  MR::getJMapInfoArg0NoInit(rIter, &mNumRings);
  MR::getJMapInfoArg3NoInit(rIter, &mPrizeRingLife);

  for (int i = 0; i < 5; i++) {
    PrizeRing *pNewRing = new PrizeRing();
    pNewRing->initWithoutIter();
    mPrizeRingGroup->registerActor(pNewRing);
  }
}

PlayerPoseSetterInWater::PlayerPoseSetterInWater(const TVec3f &rVec,
                                                 Syati *pSyati)
    : _0(rVec), _C(pSyati->_8C), _1C(),
      _20(pSyati->mMarioMoveLocalOffsetVec.toVecPtr()) {}

void Syati::initPose() {
  MR::makeQuatFromRotate(&_8C, this);
  mPlayerPoseSetterInWater = new PlayerPoseSetterInWater(mTranslation, this);
}

void Syati::initTalking(const JMapInfoIter &rIter) {
  mTalkMessageCtrl = MR::createTalkCtrl(
      this, rIter, "SyatiRing", TVec3f(0.0f, 0.0f, 0.0f), mBalloonFollowMtx);
  MR::setDistanceToTalk(mTalkMessageCtrl, 2500.0f);
  mActorCameraInfo = MR::createActorCameraInfo(rIter);
  MR::initMultiActorCamera(this, rIter, &mActorCameraInfo, "会話");
  MR::initMultiActorCamera(this, rIter, &mActorCameraInfo, "開始デモ");
  MR::getJMapInfoArg1NoInit(rIter, &mHideOnShoreMode);
  const char *pObjectName = "";
  MR::getObjectName(&pObjectName, rIter);

  if (!MR::isEqualString(pObjectName, "Syati")) {
    MR::onRootNodeAutomatic(mTalkMessageCtrl);
  }
}

void Syati::updateSwimCommon() {
  f32 speed = -1;
  __kAutoMap_800542c0(this, MR::getCurrentRailPointNo(this), &speed);

  if (5000.0f <= MR::calcDistanceToPlayer(mTranslation)) {
    speed = 3;
  }

  MR::moveCoordAndFollowTrans(this, static_cast<f32>(speed));
  updatePoseByRail();

  if (!MR::isDead(mRaceManagerLayout) && !mRaceManagerLayout->isStart()) {
    mRaceManagerLayout->kill();
  }

  MR::startLevelSound(this, "SE_SM_LV_SYATI_SWIM");
}

void Syati::updatePoseByRail() {
  TVec3f direction;
  MR::calcRailPosAtCoord(&direction, this, 600.0f + MR::getRailCoord(this));
  TVec3f railPosition;
  MR::calcRailPosAtCoord(&railPosition, this, MR::getRailCoord(this));
  direction.sub(railPosition);

  TVec3f railDirectionOnPlane(MR::getRailDirection(this));
  MR::vecKillElement(railDirectionOnPlane, mGravity, &railDirectionOnPlane);
  MR::normalizeOrZero(&railDirectionOnPlane);
  TVec3f directionOnPlane(direction);
  MR::vecKillElement(directionOnPlane, mGravity, &directionOnPlane);

  if (!MR::isNearZero(directionOnPlane, 0.001f)) {
    MR::normalize(&directionOnPlane);
  } else {
    directionOnPlane.set(railDirectionOnPlane);
  }

  MR::vecBlend(&_9C, directionOnPlane, _9C, 0.04f);
  TVec3f turnAxis = railDirectionOnPlane.cross(_9C);
  MR::normalizeOrZero(&turnAxis);
  TQuat4f roll;
  roll.set(0.0f, 0.0f, 0.0f, 1.0f);
  TVec3f up = -mGravity;
  f32 dot = railDirectionOnPlane.dot(_9C);
  f32 rad = acos(dot);

  if (dot < 1.0f) {
    f32 dot2 = turnAxis.dot(mGravity);
    if (dot2 < 0.0f) {
      roll.setEulerZ(-1.0f * rad);
    } else if (0.0f < dot2) {
      roll.setEulerZ(rad);
    }
  }

  if (!MR::isSameDirection(direction, up, 0.01f)) {
    TQuat4f rotation;
    MR::makeQuatFromVec(&rotation, direction, up);
    rotation.mult(rotation, roll);
    _8C.slerp(rotation, 0.04);
  }
}

void Syati::updateNumRingPassed() {
  bool isRingPassed = false;

  for (int i = 0; i < mPrizeRingGroup->mNumObjs; i++) {
    PrizeRing *pPrizeRing =
        static_cast<PrizeRing *>(mPrizeRingGroup->getActor(i));

    if (MR::isDead(pPrizeRing)) {
      continue;
    }

    if (pPrizeRing->isReadyToPass()) {
      pPrizeRing->setNervePass();
      isRingPassed = true;
      mPrizeRingCount++;
      MR::incPlayerLife(1);
    }

    if (pPrizeRing->isReadyToKill()) {
      pPrizeRing->kill();
    } else {
      continue;
    }

    if (mPrizeRingCount == mNumRings) {
      killAllRings();
      setNerve(GET_NERVE(Syati, SyatiWaitStarAppeared));
    }
  }

  if (isRingPassed && mPrizeRingCount != mNumRings) {
    syncNumRingLeftToActiveRings();
  }
}

void Syati::updateBlink() {
  mBlinkTimer--;

  if (mBlinkTimer < 0) {
    MR::startBva(this, "Blink");
    s16 frame = MR::getBvaCtrl(this)->mEnd;
    u32 rand = MR::getRandom(0x78L, 0xF0L);
    mBlinkTimer = frame + rand;
  } else if (MR::isBvaStopped(this)) {
    MR::startBva(this, "Open");
  }
}

bool Syati::isReadyToEmitRing() const {
  if (mPrizeRingCount == mNumRings) {
    return false;
  }

  if (mPrizeRingGroup->getDeadActor() == nullptr) {
    return false;
  }

  const s32 currentPoint = MR::getCurrentRailPointNo(this);
  if (currentPoint == mCurrentRailPointNo) {
    return false;
  }

  f32 dist = 0.0f;
  MR::calcDistanceToNextRailPoint(this, &dist);

  if (600.0f < dist) {
    return false;
  }

  s32 arg = -1;
  s32 point = MR::getNextRailPointNo(this);
  MR::getRailPointArg0NoInit(this, point, &arg);
  return arg == 0;
}

void Syati::syncNumRingLeftToActiveRings() {
  PrizeRing *pPrizeRing;

  for (int i = 0; i < 5; i++) {
    pPrizeRing = static_cast<PrizeRing *>(mPrizeRingGroup->getActor(i));
    if (MR::isDead(pPrizeRing)) {
      continue;
    }

    if (pPrizeRing->isPassed()) {
      continue;
    }

    pPrizeRing->setNumber(mNumRings - mPrizeRingCount);
  }
}

void Syati::resetScore() {
  mPrizeRingCount = 0;
  mCurrentRailPointNo = -1;
  MR::resetNode(mTalkMessageCtrl);
  killAllRings();
  MR::moveCoordToRailPoint(this, 0);
}

void Syati::killAllRings() {
  for (int i = 0; i < 5; i++) {
    PrizeRing *pPrizeRing =
        static_cast<PrizeRing *>(mPrizeRingGroup->getActor(i));

    if (!MR::isDead(pPrizeRing)) {
      pPrizeRing->kill();
    }
  }
}

void Syati::emitRing() {
  PrizeRing *pPrizeRing =
      static_cast<PrizeRing *>(mPrizeRingGroup->getDeadActor());
  TVec3f position;
  f32 coord = MR::getRailCoord(this);
  coord += 600.0f;
  MR::calcRailPosAtCoord(&position, this, coord);
  pPrizeRing->mTranslation.set(position);
  TVec3f direction;
  MR::calcRailDirectionAtCoord(&direction, this, coord);
  TPos3f mtx;
  MR::calcMtxFromGravityAndZAxis(&mtx, this, mGravity, direction);

  TVec3f rotation;
  mtx.getEuler(rotation);
  pPrizeRing->mRotation.set(rotation.x * 57.29578f, rotation.y * 57.29578f,
                            rotation.z * 57.29578f);
  pPrizeRing->appear();
  pPrizeRing->setNumber(mNumRings - mPrizeRingCount);

  if (mPrizeRingLife > 0) {
    pPrizeRing->setLife(mPrizeRingLife);
  }

  mCurrentRailPointNo = MR::getCurrentRailPointNo(this);
}

void Syati::setupBalloonFollowMtx(const TVec3f &rVec) {
  mBalloonFollowMtx.setQuat(_8C);
  mBalloonFollowMtx.setTrans(mTranslation);

  TVec3f position = rVec;
  mBalloonFollowMtx.mult(position, position);
  mBalloonFollowMtx.setTrans(position);
}

bool Syati::calcHeadJoint(TPos3f *pPos, const JointControllerInfo &rInfo) {
  bool nrv = false;
  nrv = isNerve(GET_NERVE(Syati, SyatiWaitOnShore)) ||
        isNerve(GET_NERVE(Syati, SyatiWaitTalkNormal)) ||
        isNerve(GET_NERVE(Syati, SyatiTalkNormal));

  if (!nrv) {
    return false;
  }

  TPos3f mtx;
  TVec3f playerDirection(*MR::getPlayerPos());
  playerDirection.sub(mTranslation);
  MR::normalizeOrZero(&playerDirection);

  if (MR::isNearZero(playerDirection, 0.001f)) {
    return false;
  }

  TVec3f playerDirectionOnPlane(playerDirection);
  playerDirectionOnPlane.y = 0.0f;
  MR::normalizeOrZero(&playerDirectionOnPlane);

  if (MR::isNearZero(playerDirectionOnPlane, 0.001f)) {
    return false;
  }

  TVec3f front;
  _8C.getZDir(front);
  MR::normalize(&front);
  TQuat4f rotation;
  rotation.set(0.0f, 0.0f, 0.0f, 1.0f);
  MR::turnQuat(&rotation, rotation, front, playerDirectionOnPlane, PI / 6);
  mtx.setQuat(rotation);
  mtx.zeroTrans();
  pPos->concat(*pPos, mtx);
  return true;
}

void Syati::control() {
  MR::setClippingRangeIncludeShadow(this, &mClippingVec, mClippingRange);
  updateNumRingPassed();
}

void Syati::calcAndSetBaseMtx() {
  MR::setBaseTRMtx(this, _8C);
  mJointControlDelegator->registerCallBack();
}

void Syati::attackSensor(HitSensor *pSender, HitSensor *pReceiver) {
  if (MR::isSensorPlayer(pReceiver)) {
    if (MR::sendArbitraryMsg(ACTMES_ENEMY_ATTACK_FLIP_MAXIMUM, pReceiver,
                             pSender)) {
      MR::startSound(this, "SE_SM_SYATI_TRAMPLED");
    }
  } else {
    MR::sendMsgPush(pReceiver, pSender);
  }
}

bool Syati::receiveMsgPlayerAttack(u32 msg, HitSensor *pSender,
                                   HitSensor *pReceiver) {
  if (MR::isMsgJetTurtleAttack(msg) || MR::isMsgStarPieceReflect(msg)) {
    return true;
  }

  return false;
}
