#include "GlobalNamespace/AudioTimeSyncController.hpp"
#include "GlobalNamespace/BeatmapCharacteristicSO.hpp" // --------------------- For checking the characteristic 360/90.
#include "GlobalNamespace/BeatmapKey.hpp"
#include "GlobalNamespace/CampaignFlowCoordinator.hpp" // --------------------- For setting clock in Campaign back to normal
#include "GlobalNamespace/FlyingGameHUDRotation.hpp" // ----------------------- Take rotation from this instead lol
#include "GlobalNamespace/LobbySetupViewController.hpp" // -------------------- NEW: For 1.16.4
#include "GlobalNamespace/MainMenuViewController.hpp"
#include "GlobalNamespace/MultiplayerLobbyController.hpp"
#include "GlobalNamespace/MultiplayerLocalInactivePlayerInGameMenuViewController.hpp"
#include "UnityEngine/RectTransform.hpp"
#include "UnityEngine/UI/Button.hpp"
#include "UnityEngine/UI/Toggle.hpp"
#include "UnityEngine/Rect.hpp"
#include "UnityEngine/Bounds.hpp"
#include <algorithm>
#include "GlobalNamespace/MultiplayerResultsViewController.hpp"
#include "GlobalNamespace/OVRPlugin.hpp"
#include "GlobalNamespace/PartyFreePlayFlowCoordinator.hpp"
#include "GlobalNamespace/PauseMenuManager.hpp"
#include "GlobalNamespace/PlayerData.hpp" // ---------------------------------- For checking if noTextandHUDs is enabled
#include "GlobalNamespace/PlayerDataModel.hpp" // ----------------------------- For checking if noTextandHUDs is enabled
#include "GlobalNamespace/PlayerSpecificSettings.hpp"
#include "GlobalNamespace/PlayerSpecificSettings.hpp" // ---------------------- For checking if noTextandHUDs is enabled
#include "GlobalNamespace/SoloFreePlayFlowCoordinator.hpp"
#ifdef BS_1_40_8
#include "GlobalNamespace/StandardLevelScenesTransitionSetupDataSO.hpp"
#else
#include "GlobalNamespace/StandardLevelScenesTransitionSetupData.hpp" // ---- For checking if it's a 360/90 Map
#include "GlobalNamespace/BeatmapCharacteristicExtensions.hpp"
#include "GlobalNamespace/GameMode.hpp"
#include "GlobalNamespace/BeatmapKey.hpp"
#include "GlobalNamespace/BeatmapLevel.hpp"
#include "GlobalNamespace/OverrideEnvironmentSettings.hpp"
#include "GlobalNamespace/ColorScheme.hpp"
#include "GlobalNamespace/GameplayModifiers.hpp"
#include "GlobalNamespace/PlayerSpecificSettings.hpp"
#include "GlobalNamespace/PracticeSettings.hpp"
#include "GlobalNamespace/EnvironmentsListModel.hpp"
#include "GlobalNamespace/AudioClipAsyncLoader.hpp"
#include "GlobalNamespace/SettingsManager.hpp"
#include "GlobalNamespace/GameplayAdditionalInformation.hpp"
#include "GlobalNamespace/BeatmapDataLoader.hpp"
#include "GlobalNamespace/BeatmapLevelsEntitlementModel.hpp"
#include "GlobalNamespace/BeatmapLevelsModel.hpp"
#include "GlobalNamespace/IBeatmapLevelData.hpp"
#endif
using namespace GlobalNamespace;

#include "TMPro/FontStyles.hpp"
#include "TMPro/TMP_Text.hpp"
#include "TMPro/TextMeshPro.hpp"
#include "TMPro/TextMeshProUGUI.hpp"
using namespace TMPro;

#include "UnityEngine/Canvas.hpp"
#include "UnityEngine/CanvasRenderer.hpp"
#include "UnityEngine/CanvasRenderer.hpp"
#include "UnityEngine/GameObject.hpp"
#include "UnityEngine/MonoBehaviour.hpp"
#include "UnityEngine/Quaternion.hpp"
#include "UnityEngine/RenderMode.hpp"
#include "UnityEngine/SceneManagement/Scene.hpp"
#include "UnityEngine/TextAnchor.hpp"
#include "UnityEngine/Vector2.hpp"
#include "UnityEngine/Vector3.hpp"
using namespace UnityEngine;

#include "UnityEngine/UI/CanvasScaler.hpp"
#include "UnityEngine/UI/LayoutElement.hpp"
using namespace UnityEngine::UI;

#include "HMUI/CurvedCanvasSettings.hpp"
using namespace HMUI;

#ifdef BS_1_40_8
#include "beatsaber-hook/shared/utils/hooking.hpp"
#include "beatsaber-hook/shared/utils/il2cpp-functions.hpp"
#include "bsml/shared/BSML-Lite/Creation/Layout.hpp"
#include "bsml/shared/BSML-Lite/Creation/Text.hpp"
#include "bsml/shared/BSML.hpp"
#include "conditional-dependencies/shared/main.hpp"
#include "custom-types/shared/register.hpp"
#include "scotland2/shared/loader.hpp"
#else
#include "beatsaber-hook/hooking.hpp"
#include "beatsaber-hook/api.hpp"
#include "bsml/BSML-Lite/Creation/Layout.hpp"
#include "bsml/BSML-Lite/Creation/Text.hpp"
#include "bsml/BSML.hpp"
#include "conditional-dependencies/main.hpp"
#include "custom-types/register.hpp"
#include "scotland2/loader.hpp"
#endif

#include "ClockModConfig.hpp"
#include "ClockUpdater.hpp"
#include "ClockValues.hpp"
#include "ClockViewController.hpp"
#include "main.hpp"
#include <algorithm>
#include <cmath>
using namespace ClockMod;




// Clock Default Position and other stuff stored there
Config_t Config;

// Clock Positions
ClockPos_t ClockPos;

#if !defined(MAKE_HOOK_MATCH)
#error No supported HOOK macro found, make sure that you have ran: 'qpm-rust restore' and that you have a compatible version of bs-hook
#endif

inline modloader::ModInfo modInfo = {MOD_ID, VERSION, 0}; // Stores the ID and version of our mod, and is sent to the modloader upon startup

// Returns a logger, useful for printing debug messages
Paper::ConstLoggerContext<9UL> logger() {
    static auto fastContext = Paper::Logger::WithContext<"ClockMod">();
    return fastContext;
}

float RotateSongX;

ClockRef<UnityEngine::Canvas> canvas;
ClockRef<UnityEngine::UI::VerticalLayoutGroup> layout;

namespace {
    ClockRef<MultiplayerLocalInactivePlayerInGameMenuViewController> spectatorMenu;
    ClockRef<UnityEngine::RectTransform> spectatorBar;
    ClockRef<UnityEngine::RectTransform> spectatorButton;
    UnityEngine::Vector3 songScale;
    UnityEngine::Quaternion songRotation;
    bool spectatorApplied = false;

    void ResetSpectatorPose() {
        if (spectatorApplied && canvas) {
            canvas->get_transform()->set_localScale(songScale);
            canvas->get_transform()->SetPositionAndRotation(UnityEngine::Vector3(0, 0.5f, 0), songRotation);
        }
        spectatorApplied = false;
    }

    void ClearSpectator() {
        ResetSpectatorPose();
        spectatorMenu.clear();
        spectatorButton.clear();
        spectatorBar.clear();
    }
}

void ReleaseClockObjects() {
    ClearSpectator();
    layout.clear();
    canvas.clear();
}

bool ClockReady() {
    return canvas && layout && UnityW(layout->get_transform()->GetParent());
}

// Function that sets the ClockPosition for Multiplayer Lobbies.
void MPLobbyClockPos(float MLobbyVCPosY) {
    if (!ClockReady()) return;
    layout->get_transform()->set_position(UnityEngine::Vector3(0, MLobbyVCPosY-1, 1.75));
    layout->get_transform()->set_localScale(UnityEngine::Vector3(0.35, 0.35, 0.35));
    layout->get_gameObject()->get_transform()->GetParent()->set_eulerAngles(UnityEngine::Vector3(0, 0, 0));
}

MAKE_HOOK_MATCH(MainMenuViewController_DidActivate, &MainMenuViewController::DidActivate, void, MainMenuViewController* self, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) 
{
    MainMenuViewController_DidActivate(self, firstActivation, addedToHierarchy, screenSystemEnabling);

    if (!ClockReady()) {
        if (canvas) Object::Destroy(canvas.ptr()->get_gameObject());
        ReleaseClockObjects();
        auto canvas_object = UnityEngine::GameObject::New_ctor("ClockCanvas");
        canvas = canvas_object->AddComponent<UnityEngine::Canvas*>();
        auto canvas_scaler = canvas_object->AddComponent<CanvasScaler*>();
        auto canvas_renderer = canvas_object->AddComponent<CanvasRenderer*>();

        //canvas_object->AddComponent<QuestUI::Backgroundable*>()->ApplyBackgroundWithAlpha(il2cpp_utils::createcsstr("round-rect-panel"), 0.75f);

        // For reference on adding Button to clock
        //        UnityEngine::UI::Button* button = QuestUI::BeatSaberUI::CreateUIButton(rectTransform, "", "SettingsButton", il2cpp_utils::MakeDelegate<UnityEngine::Events::UnityAction*>(i2c::class_of<UnityEngine::Events::UnityAction*>(), (Il2CppObject*)nullptr, +[](Il2CppObject* obj, UnityEngine::UI::Button* button){}));
        //button->get_onClick()->AddListener(il2cpp_utils::MakeDelegate<UnityEngine::Events::UnityAction*>(i2c::class_of<UnityEngine::Events::UnityAction*>(), (Il2CppObject*)nullptr, OnClockButtonClick));
        //
        // button->get_onClick()->AddListener(il2cpp_utils::MakeDelegate<UnityEngine::Events::UnityAction*>(i2c::class_of<UnityEngine::Events::UnityAction*>(), (Il2CppObject*)nullptr, OnClockButtonClick));

        canvas_object->AddComponent<CurvedCanvasSettings*>();
        canvas_object->get_transform()->set_rotation(UnityEngine::Quaternion(0, 0, 0, 1));
        canvas_object->get_transform()->set_position(UnityEngine::Vector3(0, 0.5, 0)); // 0, 0.5, 3
        canvas_object->get_transform()->set_localScale(UnityEngine::Vector3(0.1, 0.1, 0.1));

        // This makes sure, the Clock isn't deleted when the scene changes.
        Object::DontDestroyOnLoad(canvas_object);

        // Makes the clock visible for every camera in the scene, if there ever should be more than one.
        canvas->set_renderMode(UnityEngine::RenderMode::WorldSpace);

        layout = BSML::Lite::CreateVerticalLayoutGroup(canvas_object->get_transform());
        //layout = CreateVerticalLayoutGroup(canvas_object->get_transform());
        auto clock_text = BSML::Lite::CreateText(layout->get_rectTransform(), "", TMPro::FontStyles::Normal);
        //auto clock_text = CreateText(layout->get_rectTransform(), "");

        layout->GetComponent<LayoutElement*>()->set_minWidth(7);
        layout->GetComponent<LayoutElement*>()->set_minHeight(80);
        layout->set_childAlignment(UnityEngine::TextAnchor::MiddleCenter);

        clock_text->get_gameObject()->AddComponent<ClockMod::ClockUpdater*>();

        // Check all Mod Config Values

        //if (getModConfig().InSong.GetValue()) { logger().debug("InSong true"); } else { logger().debug("InSong false"); }
        //if (getModConfig().SecToggle.GetValue()) { logger().debug("SecToggle true"); } else { logger().debug("SecToggle false"); }
        //if (getModConfig().FontSize.GetValue()) { logger().debug("FontSize true value %s", getModConfig().FontSize.GetValue()); } else { logger().debug("FontSize false"); }
        //if (getModConfig().BattToggle.GetValue()) { logger().debug("BattToggle true"); } else { logger().debug("BattToggle false"); }
        //if (getModConfig().TwelveToggle.GetValue()) { logger().debug("TwelveToggle true"); } else { logger().debug("TwelveToggle false"); }
        //if (getModConfig().RainbowClock.GetValue()) { logger().debug("RainbowClock true"); } else { logger().debug("RainbowClock false"); }
        ////if (getModConfig().ClockColor.GetValue()) { logger().debug("ClockColor true"); } else { logger().debug("ClockColor false"); }
        //if (getModConfig().ClockPosition.GetValue()) { logger().debug("ClockPosition bottom"); } else { logger().debug("ClockPosition top"); }
        logger().info("Created clock canvas");
    }
    ClearSpectator();
    Config.IsInSong = false;
    Config.InMPLobby = false;
    // Resets Rotation/Position/Scale
    layout->get_transform()->set_position(ClockPos.MenuPosTop);
    layout->get_gameObject()->get_transform()->GetParent()->set_eulerAngles(UnityEngine::Vector3(0, 0, 0));
    layout->get_transform()->set_localScale(UnityEngine::Vector3(1, 1, 1));
    layout->get_transform()->set_localEulerAngles(UnityEngine::Vector3(0, 0, 0));
    // Enables the Clock, I mean what did you expect?
    canvas->get_gameObject()->SetActive(true);
    Config.InMP = false;
}

// Function for updating the Clock Position
void SetClockPos(UnityEngine::Vector3 Pos, UnityEngine::Vector3 Angle, float ScaleFloat) {
    if (!ClockReady()) return;
    layout->get_gameObject()->get_transform()->GetParent()->set_eulerAngles(UnityEngine::Vector3(0, 0, 0));
    layout->get_transform()->GetParent()->set_position(UnityEngine::Vector3(0, 0.5, 0));
    layout->get_transform()->set_position(Pos);
    if(Config.InRotationMap) layout->get_transform()->set_localEulerAngles(Angle); else layout->get_gameObject()->get_transform()->GetParent()->set_eulerAngles(Angle);
    songRotation = canvas->get_transform()->get_rotation();
    layout->get_transform()->set_localScale(UnityEngine::Vector3(ScaleFloat, ScaleFloat, ScaleFloat));
}

static void ConfigureSongClock() {
    ResetSpectatorPose();
    if (!ClockReady()) return;
    // Instance of PlayerDataModel the noTextAndHUDs variable specifically
    Config.noTextAndHUD = false;
    auto playerDataModel = UnityEngine::Object::FindObjectOfType<PlayerDataModel*>();
    if (playerDataModel && playerDataModel->playerData) {
        if (auto settings = playerDataModel->playerData->get_playerSpecificSettings())
            Config.noTextAndHUD = settings->noTextsAndHuds;
    }

    //float LayoutClockPosX = layout->get_transform()->get_position().x;
    //float LayoutClockPosY = layout->get_transform()->get_position().y;
    //float LayoutClockPosZ = layout->get_transform()->get_position().z;
    //float LayoutClockRotX = layout->get_transform()->get_eulerAngles().x;
    //logger().debug("ClockPos before X %f", LayoutClockPosX);
    //logger().debug("ClockPos before Y %f", LayoutClockPosY);
    //logger().debug("ClockPos before Z %f", LayoutClockPosZ);
    //logger().debug("ClockRot before X %f", LayoutClockRotX);

    Config.InMPLobby = false;
    Config.IsInSong = true;

    bool isInReplay = false;
    static std::optional<bool (*)()> isInReplayFunc  = CondDeps::Find<bool>("replay", "IsInReplay");
    if (isInReplayFunc.has_value())
    {
        static std::optional<bool (*)()> isInRenderFunc  = CondDeps::Find<bool>("replay", "IsInRender");
        bool isInRender = false;
        isInReplay = isInReplayFunc.value()();
        if (isInRenderFunc.has_value())
                isInRender = isInRenderFunc.value()();
        logger().info("Found replay mod, check in replay: {}, check in render: {}", isInReplay, isInRender);
        Config.noTextAndHUD |=  (isInReplay && !getModConfig().InReplay.GetValue()) || isInRender;
    }

    if (!getModConfig().InSong.GetValue() || Config.noTextAndHUD) {
        canvas->get_gameObject()->SetActive(false);
        logger().info("SetActive false");
    }
    // TODO: Tweak values
    if (/*Config.InMP ||*/ Config.InRotationMap) { // Checks if in a map with RotationEvents (360/90) or in a MP Song.
        if (getModConfig().ClockPosition.GetValue()) { // Then checks if the clock is set to be at the Top or the Bottom
            SetClockPos(ClockPos.RotateSongPosDown, ClockPos.RotateSongRotationDown, ClockPos.RotateSongScaleDown);
            logger().info("SetPos 360/MP Bottom");
        }
        else { 
        logger().info("SetPos 360/MP Top");
        SetClockPos(ClockPos.RotateSongPosTop, ClockPos.RotateSongRotationTop, ClockPos.RotateSongScaleTop);

        //LayoutClockPosX = layout->get_transform()->get_position().x;
        //LayoutClockPosY = layout->get_transform()->get_position().y;
        //LayoutClockPosZ = layout->get_transform()->get_position().z;
        //logger().debug("ClockPos X %f", LayoutClockPosX);
        //logger().debug("ClockPos Y %f", LayoutClockPosY);
        //logger().debug("ClockPos Z %f", LayoutClockPosZ);
        }
    }
    else if (getModConfig().ClockPosition.GetValue()) { // When in a normal Map do this.
        // If set to be at the Bottom do this.
        //auto Pos = UnityEngine::Vector3(0, -4.45, 2);
        //auto Angle = UnityEngine::Vector3(45, 0, 0);
        //auto Scale = UnityEngine::Vector3(ClockPos.NormalSongScaleDown, ClockPos.NormalSongScaleDown, ClockPos.NormalSongScaleDown);
        SetClockPos(ClockPos.NormalSongPosDown, ClockPos.NormalSongRotationDown, ClockPos.NormalSongScaleDown);
        //LayoutClockPosX = layout->get_transform()->get_position().x;
        //LayoutClockPosY = layout->get_transform()->get_position().y;
        //LayoutClockPosZ = layout->get_transform()->get_position().z;
        //LayoutClockRotX = layout->get_transform()->get_eulerAngles().x;
        //logger().debug("ClockPos after X %f", LayoutClockPosX);
        //logger().debug("ClockPos after Y %f", LayoutClockPosY);
        //logger().debug("ClockPos after Z %f", LayoutClockPosZ);
        //logger().debug("ClockRot after X %f", LayoutClockRotX);
        logger().info("In Normal Map set to Bottom");
    }
    else {
        // Otherwise it will do this.
        //auto Pos = UnityEngine::Vector3(0, -1.7, 5.6);
        //auto Angle = UnityEngine::Vector3(-10, 0, 0);
        //auto Scale = UnityEngine::Vector3(1, 1, 1);
        auto pos = ClockPos.NormalSongPosTop;
        if (isInReplay) pos.y += 0.4f;
        SetClockPos(pos, ClockPos.NormalSongRotationTop, ClockPos.NormalSongScaleTop);
        logger().info("In Normal Map set to Top");
    } 
}

// TODO: Use a different hook, this one is too small and causes issues
MAKE_HOOK_MATCH(AudioTimeSyncController_StartSong, &AudioTimeSyncController::StartSong, void, AudioTimeSyncController* self, float startTimeOffset) {
    AudioTimeSyncController_StartSong(self, startTimeOffset);
    ConfigureSongClock();
}

using SpectatorMenu = GlobalNamespace::MultiplayerLocalInactivePlayerInGameMenuViewController;

MAKE_HOOK_MATCH(SpectatorMenu_Start, &SpectatorMenu::Start, void, SpectatorMenu* self) {
    SpectatorMenu_Start(self);
    auto bar = self->_mainBar;
    auto rect = bar ? bar->GetComponent<UnityEngine::RectTransform*>() : nullptr;
    if (!rect) {
        logger().warn("Spectator controls have no RectTransform");
        return;
    }
    // MainBar spans the menu, but the disconnect button sits in the visible
    // SpectatorBar row. Use that row for height and MainBar for centering.
    spectatorButton.clear();
    auto button = self->_disconnectButton;
    if (button) {
        if (auto row = button->GetComponent<UnityEngine::RectTransform*>())
            spectatorButton = row;
    }
    spectatorMenu = self;
    spectatorBar = rect;
    // The local inactive player has its own song sync and may never call StartSong.
    if (!Config.IsInSong) ConfigureSongClock();
}

MAKE_HOOK_MATCH(SpectatorMenu_Destroy, &SpectatorMenu::OnDestroy, void, SpectatorMenu* self) {
    if (spectatorMenu && spectatorMenu.ptr() == self) ClearSpectator();
    SpectatorMenu_Destroy(self);
}

void ClockMod::ClockUpdater::LateUpdate() {
    if (!Config.IsInSong || !spectatorBar || !canvas || !layout || !text) {
        ResetSpectatorPose();
        return;
    }

    // The local spectator controls move with the platform. Keep our persistent
    // canvas independent of their visibility and the remote player's lane.
    auto panel = spectatorBar->get_rect();
    auto bottom = getModConfig().ClockPosition.GetValue();
    auto localEdge = UnityEngine::Vector3(panel.get_center().x,
        bottom ? panel.get_yMin() : panel.get_yMax(), 0);
    if (spectatorButton) {
        auto row = spectatorButton->get_rect();
        auto buttonEdge = spectatorButton->TransformPoint(UnityEngine::Vector3(
            row.get_center().x, bottom ? row.get_yMin() : row.get_yMax(), 0));
        localEdge.y = spectatorBar->InverseTransformPoint(buttonEdge).y;
    }
    auto edge = spectatorBar->TransformPoint(localEdge);
    auto root = canvas->get_transform();
    if (!spectatorApplied) {
        songScale = root->get_localScale();
        spectatorApplied = true;
    }
    // Render at panel depth. Compensate for the song layout's scale because
    // the bottom preset normally sits much closer than the top preset.
    constexpr float spectatorTextScale = 0.04f;
    float unit = spectatorTextScale / std::max(0.01f, layout->get_transform()->get_localScale().x);
    root->set_localScale(UnityEngine::Vector3(unit, unit, unit));
    root->set_rotation(spectatorBar->get_rotation());

    // Align the actual text, not the canvas pivot or the large layout rect.
    auto bounds = text->get_textBounds();
    auto center = text->get_transform()->TransformPoint(bounds.get_center());
    // The live score rows extend left over the top of the control strip.
    // Keep the text's right edge near the panel midpoint even with battery and seconds.
    if (!bottom && spectatorMenu) {
        auto scores = spectatorMenu->_detailsToggle;
        if (scores && scores->get_isOn()) {
            constexpr float scoreClearance = 0.10f; // metres available right of centre
            float shift = std::max(0.0f, bounds.get_extents().x * spectatorTextScale - scoreClearance);
            edge = UnityEngine::Vector3::op_Subtraction(edge,
                UnityEngine::Vector3::op_Multiply(spectatorBar->get_right(), shift));
        }
    }
    float gap = 0.045f + bounds.get_extents().y * spectatorTextScale;
    auto target = UnityEngine::Vector3::op_Addition(edge,
        UnityEngine::Vector3::op_Multiply(spectatorBar->get_up(), bottom ? -gap : gap));
    root->set_position(UnityEngine::Vector3::op_Addition(root->get_position(),
        UnityEngine::Vector3::op_Subtraction(target, center)));
}


//MAKE_HOOK_MATCH(SceneManager_Internal_ActiveSceneChanged, &UnityEngine::SceneManagement::SceneManager::Internal_ActiveSceneChanged, void, UnityEngine::SceneManagement::Scene prevScene, UnityEngine::SceneManagement::Scene nextScene) {
//    SceneManager_Internal_ActiveSceneChanged(prevScene, nextScene);
//    if (nextScene.IsValid()) {
//        std::string sceneName = to_utf8(csstrtostr(nextScene.get_name()));
//        logger().info("Scene found: %s", sceneName.data());
//        if (sceneName.find("GameCore") != std::string::npos) {
//            // Instance of PlayerDataModel the noTextAndHUDs variable specifically
//            Config.noTextAndHUD = UnityEngine::Object::FindObjectOfType<PlayerDataModel*>()->playerData->playerSpecificSettings->noTextsAndHuds;
//
//            float LayoutClockPosX = layout->get_transform()->get_position().x;
//            float LayoutClockPosY = layout->get_transform()->get_position().y;
//            float LayoutClockPosZ = layout->get_transform()->get_position().z;
//            float LayoutClockRotX = layout->get_transform()->get_eulerAngles().x;
//            logger().debug("ClockPos before X %f", LayoutClockPosX);
//            logger().debug("ClockPos before Y %f", LayoutClockPosY);
//            logger().debug("ClockPos before Z %f", LayoutClockPosZ);
//            logger().debug("ClockRot before X %f", LayoutClockRotX);
//
//            Config.InMPLobby = false;
//            Config.IsInSong = true;
//
//            if (!getModConfig().InSong.GetValue() || Config.noTextAndHUD) {
//                canvas->get_gameObject()->SetActive(false);
//                logger().info("SetActive false");
//            }
//            // TODO: Tweak values
//            if (/*Config.InMP ||*/ Config.InRotationMap) { // Checks if in a map with RotationEvents (360/90) or in a MP Song.
//                if (getModConfig().ClockPosition.GetValue()) { // Then checks if the clock is set to be at the Top or the Bottom
//                    SetClockPos(ClockPos.RotateSongPosDown, ClockPos.RotateSongRotationDown, ClockPos.RotateSongScaleDown);
//                    logger().debug("SetPos 360/MP Bottom");
//                }
//                else {
//                    logger().debug("SetPos 360/MP Top");
//                    SetClockPos(ClockPos.RotateSongPosTop, ClockPos.RotateSongRotationTop, ClockPos.RotateSongScaleTop);
//
//                    LayoutClockPosX = layout->get_transform()->get_position().x;
//                    LayoutClockPosY = layout->get_transform()->get_position().y;
//                    LayoutClockPosZ = layout->get_transform()->get_position().z;
//                    logger().debug("ClockPos X %f", LayoutClockPosX);
//                    logger().debug("ClockPos Y %f", LayoutClockPosY);
//                    logger().debug("ClockPos Z %f", LayoutClockPosZ);
//                }
//            }
//            else if (getModConfig().ClockPosition.GetValue()) { // When in a normal Map do this.
//                // If set to be at the Bottom do this.
//                //auto Pos = UnityEngine::Vector3(0, -4.45, 2);
//                //auto Angle = UnityEngine::Vector3(45, 0, 0);
//                //auto Scale = UnityEngine::Vector3(ClockPos.NormalSongScaleDown, ClockPos.NormalSongScaleDown, ClockPos.NormalSongScaleDown);
//                SetClockPos(ClockPos.NormalSongPosDown, ClockPos.NormalSongRotationDown, ClockPos.NormalSongScaleDown);
//                LayoutClockPosX = layout->get_transform()->get_position().x;
//                LayoutClockPosY = layout->get_transform()->get_position().y;
//                LayoutClockPosZ = layout->get_transform()->get_position().z;
//                LayoutClockRotX = layout->get_transform()->get_eulerAngles().x;
//                logger().debug("ClockPos after X %f", LayoutClockPosX);
//                logger().debug("ClockPos after Y %f", LayoutClockPosY);
//                logger().debug("ClockPos after Z %f", LayoutClockPosZ);
//                logger().debug("ClockRot after X %f", LayoutClockRotX);
//                //logger().debug("In Normal Map set to Bottom");
//            }
//            else {
//                // Otherwise it will do this.
//                //auto Pos = UnityEngine::Vector3(0, -1.7, 5.6);
//                //auto Angle = UnityEngine::Vector3(-10, 0, 0);
//                //auto Scale = UnityEngine::Vector3(1, 1, 1);
//                SetClockPos(ClockPos.NormalSongPosTop, ClockPos.NormalSongRotationTop, ClockPos.NormalSongScaleTop);
//                //logger().debug("In Normal Map set to Top");
//            }
//        }
//    }
//}

//MAKE_HOOK_MATCH(AudioTimeSyncController_StopSong, &AudioTimeSyncController::StopSong, void, AudioTimeSyncController* self) {
//    AudioTimeSyncController_StopSong(self);
//    Config.IsInSong = false;
//    layout->get_transform()->set_position(UnityEngine::Vector3(0, Config.ClockY, Config.ClockZ));
//}

MAKE_HOOK_MATCH(CampaignFlowCoordinator_DidActivate, &CampaignFlowCoordinator::DidActivate, void, CampaignFlowCoordinator* self, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) {
    CampaignFlowCoordinator_DidActivate(self, firstActivation, addedToHierarchy, screenSystemEnabling);
    if (!ClockReady()) return;

    if (!getModConfig().InSong.GetValue() || Config.noTextAndHUD) {
        canvas->get_gameObject()->SetActive(true);
        logger().info("SetActive true Campaign");
    }

    ClearSpectator();
    Config.IsInSong = false;
    Config.InRotationMap = false;

    //layout->get_transform()->set_rotation(UnityEngine::Quaternion(0, 0, 0, 1));
    layout->get_transform()->set_position(ClockPos.MenuPosTop);
    layout->get_gameObject()->get_transform()->GetParent()->set_eulerAngles(UnityEngine::Vector3(0, 0, 0));
    layout->get_transform()->set_localScale(UnityEngine::Vector3(1, 1, 1));
    layout->get_transform()->set_localEulerAngles(UnityEngine::Vector3(0, 0, 0));
}

MAKE_HOOK_MATCH(PartyFreePlayFlowCoordinator_SinglePlayerLevelSelectionFlowCoordinatorDidActivate, &PartyFreePlayFlowCoordinator::SinglePlayerLevelSelectionFlowCoordinatorDidActivate, void, PartyFreePlayFlowCoordinator* self, bool firstActivation, bool addedToHierarchy) {
    PartyFreePlayFlowCoordinator_SinglePlayerLevelSelectionFlowCoordinatorDidActivate(self, firstActivation, addedToHierarchy);
    if (!ClockReady()) return;

    if (!getModConfig().InSong.GetValue() || Config.noTextAndHUD) {
        canvas->get_gameObject()->SetActive(true);
        logger().info("SetActive true PartyFreePlay");
    }

    ClearSpectator();
    Config.IsInSong = false;
    Config.InRotationMap = false;

    //layout->get_transform()->set_rotation(UnityEngine::Quaternion(0, 0, 0, 1));
    layout->get_transform()->set_position(ClockPos.MenuPosTop);
    layout->get_gameObject()->get_transform()->GetParent()->set_eulerAngles(UnityEngine::Vector3(0, 0, 0));
    layout->get_transform()->set_localScale(UnityEngine::Vector3(1, 1, 1));
    layout->get_transform()->set_localEulerAngles(UnityEngine::Vector3(0, 0, 0));
}

MAKE_HOOK_MATCH(SoloFreePlayFlowCoordinator_SinglePlayerLevelSelectionFlowCoordinatorDidActivate, &SoloFreePlayFlowCoordinator::SinglePlayerLevelSelectionFlowCoordinatorDidActivate, void, SoloFreePlayFlowCoordinator* self, bool firstActivation, bool addedToHierarchy) {
    SoloFreePlayFlowCoordinator_SinglePlayerLevelSelectionFlowCoordinatorDidActivate(self, firstActivation, addedToHierarchy);
    if (!ClockReady()) return;

    if (!getModConfig().InSong.GetValue() || Config.noTextAndHUD) {
        canvas->get_gameObject()->SetActive(true);
        logger().info("SetActive true SoloFreePlay");
    }

    ClearSpectator();
    Config.IsInSong = false;
    Config.InRotationMap = false;
    //    layout->get_transform()->set_position(UnityEngine::Vector3(0, Config.ClockY, Config.ClockZ));
    //layout->get_transform()->(UnityEngine::Quaternion(0, 0, 0, 1));
    layout->get_transform()->set_position(ClockPos.MenuPosTop);
    layout->get_gameObject()->get_transform()->GetParent()->set_eulerAngles(UnityEngine::Vector3(0, 0, 0));
    layout->get_transform()->set_localScale(UnityEngine::Vector3(1, 1, 1));
    layout->get_transform()->set_localEulerAngles(UnityEngine::Vector3(0, 0, 0));
}

MAKE_HOOK_MATCH(PauseMenuManager_ShowMenu, &PauseMenuManager::ShowMenu, void, PauseMenuManager* self) {
    PauseMenuManager_ShowMenu(self);
    if (!ClockReady()) return;

    if (!getModConfig().InSong.GetValue() || Config.noTextAndHUD) {
        canvas->get_gameObject()->SetActive(true);
        logger().info("SetActive true PauseMenu");
    }
}

MAKE_HOOK_MATCH(PauseMenuManager_StartResumeAnimation, &PauseMenuManager::StartResumeAnimation, void, PauseMenuManager* self) {
    PauseMenuManager_StartResumeAnimation(self);
    if (!ClockReady()) return;

    if (!getModConfig().InSong.GetValue() || Config.noTextAndHUD) {
        canvas->get_gameObject()->SetActive(false);
        logger().info("SetActive false PauseMenu");
    }
}

// TODO: Use the below information wisely
// Check the beatmap characteristic and set the Config.InRotationMap to true if it requires 360 Movement.
#ifdef BS_1_40_8
MAKE_HOOK_MATCH(StandardLevelScenesTransitionSetupDataSO_Init, &StandardLevelScenesTransitionSetupDataSO::InitAndSetupScenes, void, StandardLevelScenesTransitionSetupDataSO* self, PlayerSpecificSettings* settings, StringW backText, bool paused) {
    StandardLevelScenesTransitionSetupDataSO_Init(self, settings, backText, paused);
    if (self->beatmapKey.beatmapCharacteristic->containsRotationEvents) {
#else
MAKE_HOOK_MATCH(StandardLevelScenesTransitionSetupDataSO_Init, &StandardLevelScenesTransitionSetupData::Init, void, StandardLevelScenesTransitionSetupData* self,
                GameMode gameMode, by_ref<const BeatmapKey> beatmapKey, BeatmapLevel* beatmapLevel, OverrideEnvironmentSettings* overrideEnvironmentSettings,
                ColorScheme* playerOverrideColorScheme, bool playerOverrideLightshowColors, GameplayModifiers* gameplayModifiers, PlayerSpecificSettings* playerSpecificSettings,
                PracticeSettings* practiceSettings, EnvironmentsListModel* environmentsListModel, AudioClipAsyncLoader* audioClipAsyncLoader, SettingsManager* settingsManager,
                GameplayAdditionalInformation* gameplayAdditionalInformation, BeatmapDataLoader* beatmapDataLoader, BeatmapLevelsEntitlementModel* beatmapLevelsEntitlementModel,
                BeatmapLevelsModel* beatmapLevelsModel, IBeatmapLevelData* beatmapLevelData) {
    StandardLevelScenesTransitionSetupDataSO_Init(self, gameMode, beatmapKey, beatmapLevel, overrideEnvironmentSettings, playerOverrideColorScheme, playerOverrideLightshowColors,
                                                  gameplayModifiers, playerSpecificSettings, practiceSettings, environmentsListModel, audioClipAsyncLoader, settingsManager,
                                                  gameplayAdditionalInformation, beatmapDataLoader, beatmapLevelsEntitlementModel, beatmapLevelsModel, beatmapLevelData);

    // 1.45 identifies characteristics by enum instead of BeatmapCharacteristicSO.
    if (BeatmapCharacteristicExtensions::ContainsRotationEvents(beatmapKey->characteristic)) {
#endif
        logger().debug("Loaded 360/90 Map");
        Config.InRotationMap = true;
    }
    else {
        logger().debug("Loaded Normal Map");
        Config.InRotationMap = false;
    }
}

MAKE_HOOK_MATCH(FlyingGameHUDRotation_FixedUpdate, &FlyingGameHUDRotation::FixedUpdate, void, GlobalNamespace::FlyingGameHUDRotation* self) {
    FlyingGameHUDRotation_FixedUpdate(self);
    if (!ClockReady()) return;
    layout->get_gameObject()->get_transform()->GetParent()->set_eulerAngles(UnityEngine::Vector3(0, self->_yAngle, 0));
}


MAKE_HOOK_MATCH(LobbySetupViewController_DidActivate, &LobbySetupViewController::DidActivate, void, LobbySetupViewController* self, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) {
    LobbySetupViewController_DidActivate(self, firstActivation, addedToHierarchy, screenSystemEnabling);
    if (!ClockReady()) return;

    if (!getModConfig().InSong.GetValue() || Config.noTextAndHUD) {
        canvas->get_gameObject()->SetActive(true);
        logger().info("SetActive true Multiplayer Lobby");
    }
    layout->get_transform()->set_localEulerAngles(UnityEngine::Vector3(0, 0, 0));

    auto MLobbyVCPosY = self->get_transform()->get_position().y;
    Config.InMPLobby = true;
    ClearSpectator();
    Config.IsInSong = false;
    Config.InMP = true;
    Config.InRotationMap = false;
//    logger().debug("%g", MLobbyVCPosY);
    MPLobbyClockPos(MLobbyVCPosY);
    if (Config.InMP == true) { logger().debug("CLobby, InMP is True"); }

}

MAKE_HOOK_MATCH(MultiplayerResultsViewController_DidActivate, &MultiplayerResultsViewController::DidActivate, void, MultiplayerResultsViewController* self, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) {
    MultiplayerResultsViewController_DidActivate(self, firstActivation, addedToHierarchy, screenSystemEnabling);
    if (!ClockReady()) return;

    if (!getModConfig().InSong.GetValue() || Config.noTextAndHUD) {
        canvas->get_gameObject()->SetActive(true);
        logger().info("SetActive true MPResultsVC");
    }
    layout->get_transform()->set_localEulerAngles(UnityEngine::Vector3(0, 0, 0));

    auto MLobbyVCPosY = self->get_transform()->get_position().y;
    Config.InMPLobby = true;
    ClearSpectator();
    Config.IsInSong = false;
    Config.InMP = true;
    Config.InRotationMap = false;
    //  logger().debug("%g", MLobbyVCPosY);
    MPLobbyClockPos(MLobbyVCPosY);
    if (Config.InMP) { logger().debug("MRVC, InMP is True"); }
}

MAKE_HOOK_MATCH(MultiplayerResultsViewController_Init, &MultiplayerResultsViewController::Init, void, MultiplayerResultsViewController* self, MultiplayerResultsData* multiplayerResultsData, BeatmapKey beatmapKey, bool showBackToLobbyButton, bool showBackToMenuButton)
{
    MultiplayerResultsViewController_Init(self, multiplayerResultsData, beatmapKey, showBackToLobbyButton, showBackToMenuButton);
    if (!ClockReady()) return;
    if (!getModConfig().InSong.GetValue() || Config.noTextAndHUD) {
        canvas->get_gameObject()->SetActive(true);
        logger().info("SetActive true MPResultsVC");
    }
    layout->get_transform()->set_localEulerAngles(UnityEngine::Vector3(0, 0, 0));

    auto MLobbyVCPosY = self->get_transform()->get_position().y;
    Config.InMPLobby = true;
    ClearSpectator();
    Config.IsInSong = false;
    Config.InMP = true;
    Config.InRotationMap = false;
    MPLobbyClockPos(MLobbyVCPosY);
    if (Config.InMP) { logger().debug("MRVC, InMP is True"); }
}
MAKE_HOOK_MATCH(MultiplayerLobbyController_DeactivateMultiplayerLobby, &MultiplayerLobbyController::DeactivateMultiplayerLobby, void, MultiplayerLobbyController* self) {
    MultiplayerLobbyController_DeactivateMultiplayerLobby(self);
    if (!ClockReady()) return;

    Config.InMPLobby = false;
    ClearSpectator();
    Config.IsInSong = false;
    //layout->get_transform()->set_rotation(UnityEngine::Quaternion(0, 0, 0, 1));
    layout->get_transform()->set_position(ClockPos.MenuPosTop);
    layout->get_gameObject()->get_transform()->GetParent()->set_eulerAngles(UnityEngine::Vector3(0, 0, 0));
    layout->get_transform()->set_localScale(UnityEngine::Vector3(1, 1, 1));
    layout->get_transform()->set_localEulerAngles(UnityEngine::Vector3(0, 0, 0));
}

#include <random>
#include "GlobalNamespace/ResultsViewController.hpp"
#include "GlobalNamespace/LevelCompletionResults.hpp"
MAKE_HOOK_MATCH(ResultsViewController_DidActivate, &ResultsViewController::DidActivate, void, ResultsViewController* self, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) {
    ResultsViewController_DidActivate(self, firstActivation, addedToHierarchy, screenSystemEnabling);
    std::vector<std::string> failTexts({ "Get Better", "fail", "lol", "learn2play", "no skills", "get skills", "loser", "hit bloq", "no comment", "you failed", "can you even play" });
    if (ClockPos.ap1 && self->_levelCompletionResults && self->_levelCompletionResults->levelEndStateType == LevelCompletionResults::LevelEndStateType::Failed) {
        ClockUpdater* clockUpdater = ClockUpdater::getInstance();
        if (clockUpdater) {
            std::random_device random_device;
            std::mt19937 engine{ random_device() };
            std::uniform_int_distribution<int> dist(0, failTexts.size() - 1);
            clockUpdater->ShowMessage(failTexts.at(dist(engine)));
        }
    }
}


// Called at the early stages of game loading
MOD_EXPORT void setup(CModInfo *info) {
    *info = modInfo.to_c();

    getModConfig().Init(modInfo);

    Paper::Logger::RegisterFileContextId(logger().tag);

    logger().info("Completed ClockMod setup!");
}

// Called later on in the game loading - a good time to install function hooks
MOD_EXPORT void late_load() {
#ifdef BS_1_40_8
    il2cpp_functions::Init();
#else
    i2c::functions::initialize();
#endif
    BSML::Init();

    logger().debug("Init ModConfig...");

    //Init/Load Config
    getModConfig().Init(modInfo);

    // Config callbacks outlive individual canvases: resolve the live instance on every call.
    getModConfig().ClockColor.AddChangeEvent([](UnityEngine::Color value) {
        if (auto clock = ClockUpdater::getInstance()) clock->SetColor(value);
    });
    getModConfig().FontSize.AddChangeEvent([](float value) {
        if (auto clock = ClockUpdater::getInstance()) {
            if (auto text = clock->getTextMesh())
                text->set_fontSize(std::isfinite(value) ? std::clamp(value, 1.0f, 5.0f) : 3.5f);
        }
    });
    auto& clockType = getModConfig().ClockType;
    if (clockType.GetValue() < 0 || clockType.GetValue() >= std::size(clockTypeStrs))
        clockType.SetValue(0);

    logger().debug("Init ModConfig...Done");

    logger().debug("CheckTime...");
    time_t rawtime;
    time(&rawtime);
    struct tm* timeinfo = localtime(&rawtime);
    // Months start at 0 so 0 = January while days start at 1
    ClockPos.ap1 = (timeinfo && timeinfo->tm_mon == 3 && timeinfo->tm_mday == 1);
    if (timeinfo)
        logger().debug("Year is: {} Day is: {} Month is: {} time is {}:{}:{}",
            timeinfo->tm_year, timeinfo->tm_mday, timeinfo->tm_mon + 1, timeinfo->tm_hour, timeinfo->tm_min, timeinfo->tm_sec);

    logger().debug("CheckTime...Done");

    logger().info("Installing Clockmod hooks...");

    auto hkLog = logger();

    custom_types::Register::AutoRegister();
    BSML::Register::RegisterSettingsMenu<ClockMod::ClockViewController*>("ClockMod");
    BSML::Register::RegisterMainMenu<ClockMod::ClockViewController*>("ClockMod", "ClockMod", "Open the ClockMod Settings");

    if (timeinfo && ((timeinfo->tm_mon == 2 && timeinfo->tm_mday == 31) || (timeinfo->tm_mon == 3 && timeinfo->tm_mday == 1))) {
        INSTALL_HOOK(hkLog, ResultsViewController_DidActivate);
    }

    INSTALL_HOOK(hkLog, MainMenuViewController_DidActivate);
    INSTALL_HOOK(hkLog, CampaignFlowCoordinator_DidActivate);
    INSTALL_HOOK(hkLog, AudioTimeSyncController_StartSong);
    INSTALL_HOOK(hkLog, SpectatorMenu_Start);
    INSTALL_HOOK(hkLog, SpectatorMenu_Destroy);
    INSTALL_HOOK(hkLog, SoloFreePlayFlowCoordinator_SinglePlayerLevelSelectionFlowCoordinatorDidActivate);
    INSTALL_HOOK(hkLog, FlyingGameHUDRotation_FixedUpdate);
    INSTALL_HOOK(hkLog, PartyFreePlayFlowCoordinator_SinglePlayerLevelSelectionFlowCoordinatorDidActivate);
    INSTALL_HOOK(hkLog, PauseMenuManager_ShowMenu);
    INSTALL_HOOK(hkLog, PauseMenuManager_StartResumeAnimation);
    INSTALL_HOOK(hkLog, StandardLevelScenesTransitionSetupDataSO_Init);
    INSTALL_HOOK(hkLog, LobbySetupViewController_DidActivate);
    INSTALL_HOOK(hkLog, MultiplayerLobbyController_DeactivateMultiplayerLobby);
    INSTALL_HOOK(hkLog, MultiplayerResultsViewController_DidActivate);
    logger().info("Installed all ClockMod hooks!");
}
