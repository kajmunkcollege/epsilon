#include "global_preferences.h"

#include "apps_container_helper.h"

GlobalPreferences GlobalPreferences::GlobalPreferencesInstance;
GlobalPreferences::GlobalPreferencesData* GlobalPreferences::s_data = nullptr;
GlobalPreferences::AppearancePreferencesData*
    GlobalPreferences::s_appearanceData = nullptr;
GlobalPreferences::AnimationsPreferencesData*
    GlobalPreferences::s_animationsData = nullptr;
GlobalPreferences::AppLayoutPreferencesData*
    GlobalPreferences::s_appLayoutData = nullptr;

void GlobalPreferences::Init() {
  Ion::Storage::FileSystem::sharedFileSystem
      ->initSystemRecord<GlobalPreferencesData>();
  s_data = Ion::Storage::FileSystem::sharedFileSystem
               ->findSystemRecord<GlobalPreferencesData>();
  if (!Ion::Storage::FileSystem::sharedFileSystem->hasRecord(
          Ion::Storage::Record(AppearancePreferencesData::k_recordName,
                               Ion::Storage::systemExtension))) {
    Ion::Storage::FileSystem::sharedFileSystem
        ->initSystemRecord<AppearancePreferencesData>();
  }
  s_appearanceData = Ion::Storage::FileSystem::sharedFileSystem
                         ->findSystemRecord<AppearancePreferencesData>();
  if (!Ion::Storage::FileSystem::sharedFileSystem->hasRecord(
          Ion::Storage::Record(AnimationsPreferencesData::k_recordName,
                               Ion::Storage::systemExtension))) {
    Ion::Storage::FileSystem::sharedFileSystem
        ->initSystemRecord<AnimationsPreferencesData>();
  }
  s_animationsData = Ion::Storage::FileSystem::sharedFileSystem
                         ->findSystemRecord<AnimationsPreferencesData>();
  if (!Ion::Storage::FileSystem::sharedFileSystem->hasRecord(
          Ion::Storage::Record(AppLayoutPreferencesData::k_recordName,
                               Ion::Storage::systemExtension))) {
    Ion::Storage::FileSystem::sharedFileSystem
        ->initSystemRecord<AppLayoutPreferencesData>();
  }
  s_appLayoutData = Ion::Storage::FileSystem::sharedFileSystem
                        ->findSystemRecord<AppLayoutPreferencesData>();
}

GlobalPreferences* GlobalPreferences::SharedGlobalPreferences() {
  assert(Ion::Storage::FileSystem::sharedFileSystem
             ->findSystemRecord<GlobalPreferencesData>() == s_data);
  return &GlobalPreferencesInstance;
}

void GlobalPreferences::setBrightnessLevel(int brightnessLevel) {
  if (s_data->m_brightnessLevel != brightnessLevel) {
    brightnessLevel = brightnessLevel < 0 ? 0 : brightnessLevel;
    brightnessLevel = brightnessLevel > Ion::Backlight::MaxBrightness
                          ? Ion::Backlight::MaxBrightness
                          : brightnessLevel;
    s_data->m_brightnessLevel = brightnessLevel;
    Ion::Backlight::setBrightness(s_data->m_brightnessLevel);
  }
}

int GlobalPreferences::sequencesInitialRank() const {
  switch (countryPreferences().sequencesInitialRank()) {
    case CountryPreferences::SequencesInitialRank::Zero:
      return 0;
    default:
      assert(countryPreferences().sequencesInitialRank() ==
             CountryPreferences::SequencesInitialRank::One);
      return 1;
  }
}


bool GlobalPreferences::builtinAppIsVisible(int snapshotIndex) const {
  if (snapshotIndex <= 0 || snapshotIndex > k_maxBuiltinApps) {
    return true;
  }
  uint32_t bit = 1u << (snapshotIndex - 1);
  return (s_appLayoutData->m_hiddenApps & bit) == 0;
}

void GlobalPreferences::setBuiltinAppVisible(int snapshotIndex, bool visible) {
  if (snapshotIndex <= 0 || snapshotIndex > k_maxBuiltinApps) {
    return;
  }
  uint32_t bit = 1u << (snapshotIndex - 1);
  if (visible) {
    s_appLayoutData->m_hiddenApps &= ~bit;
  } else {
    s_appLayoutData->m_hiddenApps |= bit;
  }
}

bool GlobalPreferences::hasCustomAppOrder() const {
  return s_appLayoutData->m_orderCount > 0;
}

int GlobalPreferences::appOrderCount() const {
  return s_appLayoutData->m_orderCount;
}

int GlobalPreferences::appOrderAtPosition(int position) const {
  assert(position >= 0 && position < s_appLayoutData->m_orderCount);
  return s_appLayoutData->m_order[position];
}

void GlobalPreferences::setAppOrder(const uint8_t* order, int count) {
  if (order == nullptr || count <= 0 || count > k_maxBuiltinApps) {
    return;
  }
  for (int i = 0; i < k_maxBuiltinApps; i++) {
    s_appLayoutData->m_order[i] = i < count ? order[i] : 0;
  }
  s_appLayoutData->m_orderCount = count;
}
