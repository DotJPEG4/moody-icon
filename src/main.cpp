#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <chrono>
#include <cstdlib>
#include <string>

using namespace geode::prelude;

struct SessionStats {
    int totalDeaths = 0;
    int levelDeaths = 0;
    int wins = 0;
    int lastLevel = -1;
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();

    static SessionStats& get() {
        static SessionStats s;
        return s;
    }

    int moodTier() const {
        if (levelDeaths >= 40 || totalDeaths >= 90) return 3; // Cooked
        if (levelDeaths >= 15 || totalDeaths >= 30) return 2; // Tilted
        if (wins > 0 && levelDeaths < 5) return 1;            // Hyped
        return 0;                                             // Chill
    }

    std::string moodTitle() const {
        switch (moodTier()) {
            case 3:  return "Absolutely Cooked";
            case 2:  return levelDeaths >= 25 ? "Coping Hard" : "Tilted";
            case 1:  return wins >= 3 ? "Unstoppable" : "Hyped";
            case 0:
            default: return totalDeaths > 0 ? "Vibing" : "Chill";
        }
    }

    std::string shortTag() const {
        switch (moodTier()) {
            case 3:  return "COOKED";
            case 2:  return "TILTED";
            case 1:  return "HYPED";
            case 0:
            default: return "CHILL";
        }
    }

    std::string roastOrPraise() const {
        switch (moodTier()) {
            case 3:  return "Take a breath. The spikes aren't going anywhere.";
            case 2:  return "Maybe one more attempt... right?";
            case 1:  return "Clean session energy. Don't jinx it.";
            case 0:
            default: return "No drama yet. Enjoy the peace.";
        }
    }

    std::string timePlayed() const {
        auto sec = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - start
        ).count();
        return std::to_string(sec / 60) + "m " + std::to_string(sec % 60) + "s";
    }
};

class $modify(MoodyPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        if (level) {
            int id = static_cast<int>(level->m_levelID);
            if (id != SessionStats::get().lastLevel) {
                SessionStats::get().lastLevel = id;
                SessionStats::get().levelDeaths = 0;
            }
        }
        return true;
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        PlayLayer::destroyPlayer(player, object);
        if (!m_isPracticeMode) {
            SessionStats::get().totalDeaths++;
            SessionStats::get().levelDeaths++;
        }
    }

    void levelComplete() {
        PlayLayer::levelComplete();
        SessionStats::get().wins++;
        SessionStats::get().levelDeaths = 0;
    }
};

class $modify(MoodyMenuLayer, MenuLayer) {
    SimplePlayer* m_moodIcon = nullptr;

    bool init() {
        if (!MenuLayer::init()) return false;

        auto gm = GameManager::sharedState();
        auto icon = SimplePlayer::create(gm->getPlayerFrame());
        icon->setColor(gm->colorForIdx(gm->getPlayerColor()));
        icon->setSecondColor(gm->colorForIdx(gm->getPlayerColor2()));
        if (gm->getPlayerGlow()) {
            icon->setGlowOutline(gm->colorForIdx(gm->getPlayerGlowColor()));
        } else {
            icon->disableGlowOutline();
        }
        icon->updateColors();
        icon->setScale(1.1f);
        m_moodIcon = icon;

        auto btn = CCMenuItemSpriteExtra::create(
            icon,
            this,
            menu_selector(MoodyMenuLayer::onMoodClick)
        );
        btn->setPosition({ 58.f, 82.f });

        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        menu->addChild(btn);
        this->addChild(menu);

        auto& stats = SessionStats::get();
        int tier = stats.moodTier();

        auto badge = CCLabelBMFont::create(stats.shortTag().c_str(), "bigFont.fnt");
        badge->setScale(0.32f);
        badge->setPosition({ 58.f, 52.f });
        this->addChild(badge);

        if (tier == 1) {
            auto up = CCEaseOut::create(CCMoveBy::create(0.24f, { 0.f, 9.f }), 2.f);
            auto down = CCEaseIn::create(CCMoveBy::create(0.24f, { 0.f, -9.f }), 2.f);
            auto spin = CCRotateBy::create(0.48f, 360.f);
            icon->runAction(CCRepeatForever::create(CCSpawn::create(
                CCSequence::create(up, down, nullptr),
                spin,
                nullptr
            )));
        } else if (tier == 2) {
            icon->setRotation(-22.f);
            icon->runAction(CCRepeatForever::create(CCSequence::create(
                CCRotateTo::create(0.55f, -32.f),
                CCRotateTo::create(0.55f, -10.f),
                nullptr
            )));
        } else if (tier == 3) {
            icon->setRotation(170.f);
            icon->setOpacity(185);
            icon->runAction(CCRepeatForever::create(CCSequence::create(
                CCRotateTo::create(0.32f, 158.f),
                CCRotateTo::create(0.32f, 182.f),
                nullptr
            )));
        } else {
            auto bobUp = CCEaseSineInOut::create(CCMoveBy::create(1.15f, { 0.f, 4.f }));
            auto bobDown = CCEaseSineInOut::create(CCMoveBy::create(1.15f, { 0.f, -4.f }));
            icon->runAction(CCRepeatForever::create(CCSequence::create(bobUp, bobDown, nullptr)));
        }

        return true;
    }

    void onMoodClick(CCObject*) {
        auto& s = SessionStats::get();

        if (m_moodIcon) {
            m_moodIcon->runAction(CCSequence::create(
                CCScaleTo::create(0.08f, 1.3f, 0.85f),
                CCScaleTo::create(0.12f, 0.95f, 1.2f),
                CCScaleTo::create(0.1f, 1.1f, 1.1f),
                nullptr
            ));
        }

        if (s.moodTier() == 3 && (std::rand() % 4 == 0)) {
            FMODAudioEngine::sharedEngine()->playEffect("s14641.ogg");
        }

        std::string msg =
            "Mood: " + s.moodTitle() + "\n"
            "Time: " + s.timePlayed() + "\n"
            "Total Deaths: " + std::to_string(s.totalDeaths) + "\n"
            "Level Deaths: " + std::to_string(s.levelDeaths) + "\n"
            "Wins: " + std::to_string(s.wins) + "\n\n"
            + s.roastOrPraise();

        FLAlertLayer::create("Cube Vitals", msg, "Gotcha")->show();
    }
};
