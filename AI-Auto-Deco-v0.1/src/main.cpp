#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <cmath>
#include <set>
#include <tuple>
using namespace geode::prelude;

constexpr int DECO_GROUP = 9999; // markiert alles, was die Mod setzt
constexpr int GLOW_ID = 503;

static bool isDeco(GameObject* obj) {
    if (!obj->m_groups) return false;
    for (int i = 0; i < obj->m_groupCount; i++)
        if ((*obj->m_groups)[i] == DECO_GROUP) return true;
    return false;
}

static std::pair<int, int> key(CCPoint p) {
    return { (int)std::lround(p.x), (int)std::lround(p.y) };
}

class $modify(DecoEditorUI, EditorUI) {
    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;

        auto win = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({ 45.f, win.height / 2 + 30.f });

        auto add = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Deco"), this, menu_selector(DecoEditorUI::onDeco));
        add->setPosition({ 0.f, 20.f });
        auto clear = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Weg"), this, menu_selector(DecoEditorUI::onClear));
        clear->setPosition({ 0.f, -20.f });

        menu->addChild(add);
        menu->addChild(clear);
        this->addChild(menu, 100);
        return true;
    }

    void onDeco(CCObject*) {
        auto selected = this->getSelectedObjects();
        if (!selected || selected->count() == 0) {
            Notification::create("Erst Blöcke auswählen", NotificationIcon::Warning)->show();
            return;
        }

        std::set<std::pair<int, int>> solids;
        std::set<std::tuple<int, int, int>> existing;
        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
            auto [x, y] = key(obj->getPosition());
            if (isDeco(obj)) existing.insert({ x, y, (int)obj->getRotation() });
            else if (obj->m_objectType == GameObjectType::Solid) solids.insert({ x, y });
        }

        // oben, rechts, unten, links
        const CCPoint dirs[4] = { {0, 30}, {30, 0}, {0, -30}, {-30, 0} };
        int count = 0;
        for (auto obj : CCArrayExt<GameObject*>(selected)) {
            if (obj->m_objectType != GameObjectType::Solid || isDeco(obj)) continue;
            for (int i = 0; i < 4; i++) {
                CCPoint pos = obj->getPosition() + dirs[i];
                if (solids.contains(key(pos))) continue; // Kante nicht frei
                auto [x, y] = key(pos);
                if (!existing.insert({ x, y, i * 90 }).second) continue;
                auto glow = m_editorLayer->createObject(GLOW_ID, pos, true);
                if (!glow) continue;
                glow->setRotation(i * 90.f);
                glow->addToGroup(DECO_GROUP);
                count++;
            }
        }
        Notification::create(fmt::format("{} Glow-Objekte gesetzt", count),
            NotificationIcon::Success)->show();
    }

    void onClear(CCObject*) {
        this->deselectAll();
        std::vector<GameObject*> remove;
        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects))
            if (isDeco(obj)) remove.push_back(obj);
        for (auto obj : remove) m_editorLayer->removeObject(obj, true);
        Notification::create(fmt::format("{} Objekte entfernt", remove.size()),
            NotificationIcon::Info)->show();
    }
};
