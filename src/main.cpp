#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/Popup.hpp>
#include <array>
#include <vector>
#include <set>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

struct Style {
    const char* name;
    const char* desc;
    ccColor3B main;
    ccColor3B second;
    ccColor3B dark;
    ccColor3B edge;
};

static const std::array<Style, 3> STYLES = {{
    {"SLAUGHTER", "black / red / spikes", {255,25,25}, {170,0,0}, {10,0,0}, {255,60,60}},
    {"TIDAL WAVE", "crystal / water", {0,170,255}, {0,255,235}, {0,20,80}, {255,255,255}},
    {"HELL", "lava / fire", {255,85,0}, {255,205,0}, {30,5,0}, {255,150,0}}
}};

class StyleForgePopup : public Popup {
protected:
    int m_style = 0;
    CCLabelBMFont* m_selected = nullptr;
    std::array<bool,4> m_opt = {true,true,true,true};

    CCLabelBMFont* label(const char* t, float sc, CCPoint p, ccColor3B c={255,255,255}) {
        auto l = CCLabelBMFont::create(t, "bigFont.fnt");
        l->setScale(sc); l->setPosition(p); l->setColor(c);
        m_mainLayer->addChild(l);
        return l;
    }

    void onStyle(CCObject* s) {
        m_style = s->getTag();
        m_selected->setPosition({85.f + m_style * 165.f, 248.f});
        m_selected->setColor(STYLES[m_style].edge);
    }
    void onOpt(CCObject* s) { int i=s->getTag(); m_opt[i]=!m_opt[i]; }

    void paint(CCNode* node, ccColor3B c) {
        if (auto spr = typeinfo_cast<CCSprite*>(node)) spr->setColor(c);
        auto children = node->getChildren();
        if (!children) return;
        for (int i=0;i<children->count();i++)
            paint(static_cast<CCNode*>(children->objectAtIndex(i)), c);
    }

    GameObject* deco(LevelEditorLayer* ed,int id,CCPoint p,ccColor3B c,
                     float sx,float sy,float rot,int op,int z) {
        auto o = ed->createObject(id,p,false);
        if (!o) return nullptr;
        o->m_objectType = GameObjectType::Decoration;
        o->setObjectColor(c);
        o->setGlowColor(c);
        paint(o,c);
        o->setScaleX(sx); o->setScaleY(sy);
        o->setRotation(rot); o->setOpacity(op); o->setZOrder(z);
        o->m_editorLayer = 9;
        return o;
    }

    void onReset(CCObject*) {
        auto ed = LevelEditorLayer::get();
        if (!ed) return;
        std::vector<GameObject*> rem;
        auto all = ed->getAllObjects();
        for (int i=0;i<all->count();i++) {
            auto o = static_cast<GameObject*>(all->objectAtIndex(i));
            if (o && o->m_editorLayer==9) rem.push_back(o);
        }
        for (auto o:rem) ed->removeObject(o,true);
        Notification::create("Removed",NotificationIcon::Success)->show();
    }

    void onDecorate(CCObject*) {
        auto ed = LevelEditorLayer::get();
        if (!ed) return;

        std::vector<CCPoint> blocks;
        std::set<std::pair<int,int>> occ;
        float minX=1e9f,maxX=-1e9f,minY=1e9f,maxY=-1e9f;

        auto all = ed->getAllObjects();
        for (int i=0;i<all->count();i++) {
            auto o = static_cast<GameObject*>(all->objectAtIndex(i));
            if (!o || o->m_editorLayer==9) continue;
            if (o->m_objectID>=1 && o->m_objectID<=7) {
                auto p=o->getPosition();
                blocks.push_back(p);
                occ.insert({(int)std::round(p.x/30.f),(int)std::round(p.y/30.f)});
                minX=std::min(minX,p.x); maxX=std::max(maxX,p.x);
                minY=std::min(minY,p.y); maxY=std::max(maxY,p.y);
            }
        }
        if (blocks.empty()) {
            Notification::create("Make layout first",NotificationIcon::Error)->show();
            return;
        }

        auto s = STYLES[m_style];
        int created=0;

        // Soft background in style color
        if (m_opt[2]) {
            for (float x=minX-90.f;x<=maxX+90.f;x+=150.f) {
                deco(ed,1886,{x,150.f},s.dark,6.f,6.f,0,150,-10);
                deco(ed,2113,{x+60.f,210.f},s.main,2.2f,2.2f,0,55,-9);
                deco(ed,1886,{x,150.f},s.main,5.f,0.22f,45,110,-8);
                created+=3;
            }
        }

        // Floor effect
        if (m_opt[3]) {
            for (float x=minX-45.f;x<=maxX+45.f;x+=22.f) {
                if (m_style==1) {
                    deco(ed,2113,{x,minY-52.f},s.second,0.8f,0.6f,0,200,-5);
                    deco(ed,2113,{x+11.f,minY-43.f},{255,255,255},0.5f,0.38f,0,180,-4);
                } else if (m_style==2) {
                    deco(ed,2113,{x,minY-52.f},s.main,0.85f,0.55f,0,220,-5);
                    deco(ed,8,{x,minY-38.f},s.second,0.45f,0.8f,0,220,-4);
                } else {
                    deco(ed,8,{x,minY-50.f},s.dark,0.85f,1.15f,0,255,-5);
                    deco(ed,1886,{x,minY-66.f},s.main,0.85f,0.4f,0,170,-6);
                }
                created+=2;
            }
        }

        for (auto p:blocks) {
            int gx=(int)std::round(p.x/30.f), gy=(int)std::round(p.y/30.f);
            bool top=!occ.count({gx,gy+1});
            bool bottom=!occ.count({gx,gy-1});
            bool left=!occ.count({gx-1,gy});
            bool right=!occ.count({gx+1,gy});

            // Dark fill + colored glow
            deco(ed,1886,p,s.dark,1.05f,1.05f,0,255,-2);
            deco(ed,1886,p,s.main,1.45f,1.45f,0,80,-3);

            // Colored frame on exposed sides
            if (top)    deco(ed,1886,{p.x,p.y+15.f},s.edge,1.05f,0.16f,0,255,1);
            if (bottom) deco(ed,1886,{p.x,p.y-15.f},s.main,1.05f,0.16f,0,255,1);
            if (left)   deco(ed,1886,{p.x-15.f,p.y},s.main,0.16f,1.05f,0,255,1);
            if (right)  deco(ed,1886,{p.x+15.f,p.y},s.main,0.16f,1.05f,0,255,1);
            created+=6;

            if (!m_opt[0] || !top) continue;

            if (m_style==0) {
                // Slaughterhouse: red triangles, cut, hanging spike
                deco(ed,8,{p.x-7.f,p.y-6.f},s.main,0.42f,0.58f,0,240,0);
                deco(ed,8,{p.x+7.f,p.y-6.f},s.main,0.42f,0.58f,0,240,0);
                deco(ed,1886,p,s.second,1.2f,0.10f,35,220,0);
                if (gx%3==0) {
                    deco(ed,1886,{p.x,p.y+75.f},s.second,0.10f,1.8f,0,220,-4);
                    deco(ed,8,{p.x,p.y+42.f},s.main,0.75f,1.15f,180,255,-4);
                }
            } else if (m_style==1) {
                // Tidal Wave: crystals and bubbles
                deco(ed,8,{p.x-7.f,p.y-5.f},s.second,0.42f,0.65f,0,240,0);
                deco(ed,8,{p.x+7.f,p.y-5.f},s.main,0.42f,0.65f,0,240,0);
                deco(ed,8,{p.x,p.y+7.f},{255,255,255},0.32f,0.48f,180,220,0);
                if (gx%3==0) {
                    deco(ed,2113,{p.x+24.f,p.y+48.f},s.second,0.42f,0.42f,0,190,-4);
                    deco(ed,2113,{p.x-18.f,p.y+78.f},s.main,0.26f,0.26f,0,170,-4);
                }
            } else {
                // Hell: fire and embers
                deco(ed,8,{p.x,p.y-3.f},s.second,0.55f,1.0f,0,240,0);
                deco(ed,8,{p.x,p.y-6.f},s.main,0.38f,0.72f,0,240,1);
                if (gx%2==0)
                    deco(ed,2113,{p.x+18.f,p.y+45.f},s.second,0.22f,0.22f,0,220,-4);
                if (gx%3==0)
                    deco(ed,8,{p.x,p.y+40.f},s.main,0.6f,1.25f,0,230,-4);
            }
            created+=4;
        }

        Notification::create(fmt::format("Built {} objects",created),
                             NotificationIcon::Success)->show();
        this->onClose(nullptr);
    }

    bool init() {
        if (!Popup::init(500.f,320.f)) return false;
        this->setTitle("STYLE FORGE");
        label("PICK A WORLD",0.42f,{250.f,278.f},{255,220,90});
        m_selected = label("SELECTED",0.36f,{85.f,248.f},STYLES[0].edge);

        for (int i=0;i<3;i++) {
            float x=85.f+i*165.f;
            auto card=CCSprite::createWithSpriteFrameName("GJ_square01_001.png");
            card->setScaleX(3.1f); card->setScaleY(2.5f);
            card->setColor(STYLES[i].dark);
            auto btn=CCMenuItemSpriteExtra::create(card,this,menu_selector(StyleForgePopup::onStyle));
            btn->setTag(i); btn->setPosition({x,185.f});
            m_buttonMenu->addChild(btn);

            for (int j=0;j<4;j++) {
                auto stripe=CCSprite::createWithSpriteFrameName("GJ_square01_001.png");
                stripe->setScaleX(1.7f); stripe->setScaleY(0.16f);
                stripe->setRotation(45.f);
                stripe->setPosition({x-28.f+j*19.f,205.f-j*7.f});
                stripe->setColor(j%2?STYLES[i].main:STYLES[i].edge);
                m_mainLayer->addChild(stripe);
            }
            label(STYLES[i].name,0.42f,{x,158.f},STYLES[i].edge);
            label(STYLES[i].desc,0.30f,{x,140.f});
        }

        const char* names[4]={"Inside","Extra","BG","Floor"};
        for (int i=0;i<4;i++) {
            float x=70.f+i*118.f;
            auto off=CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
            auto on=CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
            off->setScale(0.65f); on->setScale(0.65f);
            auto tog=CCMenuItemToggler::create(off,on,this,menu_selector(StyleForgePopup::onOpt));
            tog->setTag(i); tog->toggle(true); tog->setPosition({x,105.f});
            m_buttonMenu->addChild(tog);
            auto l=label(names[i],0.36f,{x+18.f,105.f});
            l->setAnchorPoint({0.f,0.5f});
        }

        auto remSpr=ButtonSprite::create("REMOVE","goldFont.fnt","GJ_button_06.png",0.8f);
        auto rem=CCMenuItemSpriteExtra::create(remSpr,this,menu_selector(StyleForgePopup::onReset));
        rem->setPosition({120.f,48.f}); m_buttonMenu->addChild(rem);

        auto buildSpr=ButtonSprite::create("BUILD IT","goldFont.fnt","GJ_button_01.png",1.0f);
        auto build=CCMenuItemSpriteExtra::create(buildSpr,this,menu_selector(StyleForgePopup::onDecorate));
        build->setPosition({350.f,48.f}); m_buttonMenu->addChild(build);
        return true;
    }

public:
    static StyleForgePopup* create() {
        auto r=new StyleForgePopup();
        if (r && r->init()) { r->autorelease(); return r; }
        delete r; return nullptr;
    }
};

class $modify(StyleForgeEditorUI, EditorUI) {
    void onOpen(CCObject*) { StyleForgePopup::create()->show(); }
    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;
        auto menu=CCMenu::create();
        auto spr=CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
        spr->setScale(0.7f);
        auto btn=CCMenuItemSpriteExtra::create(spr,nullptr,this,
            menu_selector(StyleForgeEditorUI::onOpen));
        menu->addChild(btn);
        menu->setPosition({35.f,CCDirector::get()->getWinSize().height-35.f});
        this->addChild(menu,100);
        return true;
    }
};
