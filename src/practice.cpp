#include "head.hpp"
#include <Geode/binding/PauseLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/loader/Dispatch.hpp>

// practice
#include <Geode/modify/UIPOptionsLayer.hpp>

class $modify(PracticeOptionsLayer, UIPOptionsLayer) {
    struct Fields {
        const CCSize size = CCDirector::sharedDirector()->getWinSize();

        // title
        CCLabelBMFont* titleLabel;
        // input menu
        PosInputBundle* posMenu, *pcpposMenu;
        // several slider menus
        InputSliderBundle* opacityMenu, * pcpScaleMenu;

        // button sprites
        CCMenuItemSpriteExtra* snapBtn;

        // map
        PracticePreviewFrame* map;

        // radios
        ListenerHandle radioReal, radioPos, radioBGC, radioBGO, radioUIC, radioDispatch;

        // in preview mode
        bool in_prev;
        // hide in preview
        PauseLayer* pauseLayer = nullptr;

        // pcp mode
        Mod* pcpmod = Loader::get()->getLoadedMod("kevadroz.practicecheckpointpermanence");
        bool pcp;
    };

    bool init() override {
        if (!this->SetupTriggerPopup::init(nullptr, nullptr, 420.f, 280.f, 1, 0.f))
            return false;

        this->m_fields->pauseLayer = findPauseLayer();

        this->m_fields->radioReal = Signal().listen(
            [this](int tag, float value) -> ListenerResult {
            this->handleSignal(tag, value);
            return ListenerResult::Stop;
        });

        this->m_fields->radioPos = PosSignal().listen(
            [this] (int tag, CCPoint pos) -> ListenerResult {
                // switch
                if (this->m_fields->pcp != bool(tag)) {
                    this->m_fields->pcp = tag;
                    if (!this->m_fields->in_prev)
                        this->setMenu(false);
                }
                // pcppos
                if (tag)
                    this->m_fields->pcpposMenu->setValue(pos);
                // my own
                else {
                    this->m_fields->posMenu->setValue(pos);
                    gm->m_practicePos = pos;
                    if (auto pl = PlayLayer::get())
                        pl->m_uiLayer->getChildByID("checkpoint-menu")->setPosition(pos);
                }

                return ListenerResult::Stop;
            }
        );

        // bg color
        this->setColor(Mod::get()->getSettingValue<ccColor3B>("bg-color"));
        this->setOpacity(0);

        // hide the frame
        this->m_mainLayer->getChildByTag(1)->setVisible(false);

        this->m_fields->titleLabel = CCLabelBMFont::create("Practice UI Modifier", "goldFont.fnt");
        this->m_fields->titleLabel->setAlignment(CCTextAlignment::kCCTextAlignmentCenter);
        this->m_fields->titleLabel->setPosition(ccp(this->m_fields->size.width / 2, this->m_fields->size.height * 3 / 4 + 80.f));
        this->m_fields->titleLabel->setScale(0.35);
        this->m_mainLayer->addChild(this->m_fields->titleLabel);

        // the center map who can be scaled in game
        this->m_fields->map = PracticePreviewFrame::create();
        this->m_fields->map->setPosition(ccp(0.f, 30.f));
        this->m_fields->map->setScale(0.25);
        this->m_fields->map->placeNode(gm->m_practicePos);
        this->m_fields->map->alphaNode(gm->m_practiceOpacity * 255);
        this->m_fields->map->setID("map");
        this->m_mainLayer->addChild(this->m_fields->map);

        // relocate the practice node
        this->m_practiceNode = this->m_fields->map->getChildByID("target");

        // my own settings menu
        auto menuOri = CCMenu::create();
        menuOri->setPositionY(this->m_fields->size.height / 4 - 120.f);
        menuOri->setContentSize(ccp(0.f, 0.f));
        menuOri->setScale(0.f);
        menuOri->setID("ori-menu");
        this->m_mainLayer->addChild(menuOri);
        // pos menu
        this->m_fields->posMenu = PosInputBundle::create();
        this->m_fields->posMenu->setPosition(ccp(0.f, 15.f));
        this->m_fields->posMenu->setID("pos-menu");
            this->m_fields->posMenu->setValue(gm->m_practicePos);
        menuOri->addChild(this->m_fields->posMenu);

        // opacity menu
        this->m_fields->opacityMenu = InputSliderBundle::create("Opacity", 0, 1, 2);
        this->m_fields->opacityMenu->setPosition(ccp(0.f, -15.f));
        this->m_fields->opacityMenu->setID("opacity-menu");
        this->m_fields->opacityMenu->setTag(1);
        this->m_fields->opacityMenu->setValue(gm->m_practiceOpacity);
        menuOri->addChild(this->m_fields->opacityMenu);

        this->m_fields->pcpmod = Loader::get()->getLoadedMod("kevadroz.practicecheckpointpermanence");

        auto menuPcp = CCMenu::create();
        menuPcp->setPositionY(this->m_fields->size.height / 4 - 120.f);
        menuPcp->setContentSize(ccp(0.f, 0.f));
        menuPcp->setID("pcp-menu");
        this->m_mainLayer->addChild(menuPcp);

        // pos menu (create it anyway)
        this->m_fields->pcpposMenu = PosInputBundle::create();
        this->m_fields->pcpposMenu->setPosition(ccp(0.f, 15.f));
        this->m_fields->pcpposMenu->setID("pcp-pos-menu");
        if (this->m_fields->pcpmod) {
            this->m_fields->pcpposMenu->setValue(
                ccp(this->m_fields->pcpmod->getSavedValue<double>("switcherMenuPositionX"),
                this->m_fields->pcpmod->getSavedValue<double>("switcherMenuPositionY")));
        }
        menuPcp->addChild(this->m_fields->pcpposMenu);

        // buttons below
            std::map<int, std::pair<const char*, SEL_MenuHandler>> btnIndexes = {
            {-80, {"optionsBtn.png"_spr, menu_selector(PracticeOptionsLayer::onOptions)}},
            {-40, {"fullscreenBtn.png"_spr, menu_selector(PracticeOptionsLayer::onPreview)}},
            {0, {"snapBtn.png"_spr, menu_selector(PracticeOptionsLayer::onSnap)}},
            {40, {"resetBtn.png"_spr, menu_selector(PracticeOptionsLayer::onResetNew)}},
            {80, {"applyBtn.png"_spr, menu_selector(PracticeOptionsLayer::onClose)}}
        };

        auto color = Mod::get()->getSettingValue<ccColor3B>("ui-color");

        for (auto [k, v] : btnIndexes) {
            auto spr = CCSprite::create(v.first);
            spr->setScale(0.6);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, v.second);
            btn->setPositionX(k);
            this->m_buttonMenu->addChild(btn);

            if (v.first == "snapBtn.png"_spr) {
                this->m_fields->snapBtn = btn;
                btn->setTag(10);
                btn->setColor(Mod::get()->getSavedValue<bool>("snap") ? ccc3(128, 255, 128) : ccc3(255, 128, 128));
            } else
                btn->setColor(color);
        }

        this->m_buttonMenu->setPositionY(-5.f);
        this->m_buttonMenu->setContentSize(ccp(0.f, 0.f));
        this->m_buttonMenu->setScale(0.5);
        this->m_buttonMenu->setID("button-menu");

        this->Transition(true, true);
        this->m_fields->map->helpTransition(true);

        this->m_fields->radioBGC = SettingChangedEventV3(Mod::get(), "bg-color").listen([this] (std::shared_ptr<SettingV3> setting) -> ListenerResult {
            auto val = Mod::get()->getSettingValue<ccColor3B>("bg-color");
            this->runAction(CCTintTo::create(0.2, val.r, val.g, val.b));
            return ListenerResult::Stop;
        });
        this->m_fields->radioBGO = SettingChangedEventV3(Mod::get(), "bg-opacity").listen([this] (std::shared_ptr<SettingV3> setting) -> ListenerResult {
            auto val = Mod::get()->getSettingValue<int64_t>("bg-opacity");
            this->runAction(CCFadeTo::create(0.2, val * 255 / 100.f));
            return ListenerResult::Stop;
        });

        this->m_fields->radioUIC = SettingChangedEventV3(Mod::get(), "ui-color").listen([this] (std::shared_ptr<SettingV3> setting) -> ListenerResult {
            auto val = Mod::get()->getSettingValue<ccColor3B>("ui-color");
            for (auto child : CCArrayExt<CCMenuItemSpriteExtra*>(this->m_buttonMenu->getChildren()))
                if (child->getTag() != 10)
                    child->setColor(val);
            if (this->m_fields->pcpmod)
                if (auto node = typeinfo_cast<CCLabelBMFont*>(this->m_mainLayer->getChildByID("pcp-menu")
                    ->getChildByID("kevadroz.practicecheckpointpermanence/switcher_scale_menu")
                    ->getChildByID("kevadroz.practicecheckpointpermanence/switcher_scale_label")))
                    node->setColor(val);
            return ListenerResult::Propagate;
        });

        this->m_fields->radioDispatch = DispatchEvent<CCPoint>(Mod::get()->getID()).listen([this] (CCPoint pos) -> ListenerResult {
            //log::debug("called dispatch");
            this->m_fields->pcpposMenu->setValue(pos);
            PosSignal().send(1, pos);
            return ListenerResult::Stop;
        });

        return true;
    }

    void Transition(bool in, bool whole) {
        this->runAction(CCEaseExponentialOut::create(CCFadeTo::create(0.3, in * Mod::get()->getSettingValue<int64_t>("bg-opacity") * 255 / 100)));
        if (whole) {
            this->m_fields->map->stopAllActions();
            this->m_fields->map->runAction(CCEaseExponentialOut::create(CCScaleTo::create(0.3, 0.25 * (in + 1))));
            if (auto child = this->m_fields->map->getChildByID("kevadroz.practicecheckpointpermanence/switcher_menu"))
                child->runAction(CCEaseExponentialOut::create(CCScaleTo::create(0.3, in)));
        } else {
            if (this->m_fields->pauseLayer)
                this->m_fields->pauseLayer->setScale(in ? 1.f : 0.f);

            this->m_fields->map->stopAllActions();
            this->m_fields->map->runAction(CCEaseExponentialOut::create(CCScaleTo::create(0.3, 1 - 0.5 * in)));
            this->m_fields->map->runAction(CCEaseExponentialOut::create(CCMoveTo::create(0.2, ccp(0.f, 30.f * in))));
        }


        this->m_fields->titleLabel->stopAllActions();
        this->m_fields->titleLabel->runAction(CCEaseExponentialOut::create(CCScaleTo::create(0.3, 0.35 * (in + 1))));
        this->m_fields->titleLabel->runAction(CCEaseExponentialOut::create(CCMoveTo::create(0.3, ccp(this->m_fields->size.width / 2, this->m_fields->size.height * 3 / 4 + 100.f - in * 50.f))));

        this->setMenu(true);

        this->m_buttonMenu->stopAllActions();
        this->m_buttonMenu->runAction(CCEaseExponentialOut::create(CCScaleTo::create(0.3, 0.5 * (in + 1))));
        this->m_buttonMenu->runAction(CCEaseExponentialOut::create(CCMoveTo::create(0.3, ccp(this->m_fields->size.width / 2, this->m_fields->size.height / 4 - 100.f + in * 45.f))));
    }

    void handleSignal(int tag, float value) {
        // escape from fullscreen preview
        if (tag == -100) {
            if (!value && this->m_fields->map->getScale() == 1)
                this->onClose(nullptr);
        }
        // x pos
        else if (tag == 114) {
            if (this->m_fields->pcp) {
                if (this->m_fields->pcpmod) {
                    this->m_fields->pcpmod->setSavedValue("switcherMenuPositionX", value);
                    this->m_fields->map->getChildByID("kevadroz.practicecheckpointpermanence/switcher_menu")->setPositionX(value);
                }
            } else {
                gm->m_practicePos.x = value;
                this->m_fields->map->placeNode(ccp(value, this->m_practiceNode->getPositionY()));
                if (auto pl = PlayLayer::get())
                    pl->m_uiLayer->getChildByID("checkpoint-menu")->setPositionX(value);
            }
        }
        // y pos
        else if (tag == 514) {
            if (this->m_fields->pcp) {
                if (this->m_fields->pcpmod) {
                    this->m_fields->pcpmod->setSavedValue("switcherMenuPositionY", value);
                    this->m_fields->map->getChildByID("kevadroz.practicecheckpointpermanence/switcher_menu")->setPositionY(value);
                }
            } else {
                gm->m_practicePos.y = value;
                this->m_fields->map->placeNode(ccp(this->m_practiceNode->getPositionX(), value));
                if (auto pl = PlayLayer::get())
                    pl->m_uiLayer->getChildByID("checkpoint-menu")->setPositionY(value);
            }
        }
        // opacity
        else if (tag == 1) {
            this->valueDidChange(-29, value);
            if (auto pl = PlayLayer::get()) {
                static_cast<CCSprite*>(pl->m_uiLayer->getChildByID("checkpoint-menu")->getChildByID("add-checkpoint-button")
                    ->getChildByID("add-checkpoint-hint"))->setOpacity(value);
                static_cast<CCSprite*>(pl->m_uiLayer->getChildByID("checkpoint-menu")->getChildByID("remove-checkpoint-button")
                    ->getChildByID("remove-checkpoint-hint"))->setOpacity(value);
            }
        }
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override { return true; }

    void ccTouchMoved(CCTouch* touch, CCEvent* event) override { }

    void ccTouchEnded(CCTouch* touch, CCEvent* event) override { }

    void onOptions(CCObject*) {
        //m_fields->pcp = !m_fields->pcp;
        //this->setMenu(false);
        geode::openSettingsPopup(Mod::get(), false);
    }

    void onPreview(CCObject*) {
        this->m_fields->in_prev = true;
        this->Transition(false, false);
    }

    void onSnap(CCObject*) {
        bool on = Mod::get()->getSavedValue<bool>("snap");
        Mod::get()->setSavedValue("snap", !on);
        this->m_fields->map->setGridVisibility(!on);
        // tint color
        this->m_fields->snapBtn->runAction(CCTintTo::create(0.2, 128 + 127 * on, 255 - 127 * on, 128));
    }

    void onResetNew(CCObject* obj) {
        auto defpos = ccp(this->m_fields->size.width / 2, 40.f);
        gm->m_practicePos = defpos;
        gm->m_practiceOpacity = 1;
        this->m_fields->map->placeNode(defpos);
        this->m_fields->map->alphaNode(255, 0.2);
        this->m_fields->posMenu->setValue(defpos);
        this->m_fields->opacityMenu->setValue(1);

        if (this->m_fields->pcpmod) {
            this->m_fields->map->getChildByID("kevadroz.practicecheckpointpermanence/switcher_menu")
                ->runAction(CCEaseExponentialOut::create(CCMoveTo::create(0.4, ccp(50.f, this->m_fields->size.height - 50.f))));
            this->m_fields->map->getChildByID("kevadroz.practicecheckpointpermanence/switcher_menu")
                ->runAction(CCEaseExponentialOut::create(CCScaleTo::create(0.4, 0.75f)));

            this->m_fields->pcpposMenu->setValue(ccp(50.f, this->m_fields->size.height - 50.f));
            this->m_mainLayer->getChildByID("pcp-menu")->getChildByID("kevadroz.practicecheckpointpermanence/switcher_scale_menu")->getChildByType<TextInput*>(0)->setString("0.75");
            this->m_mainLayer->getChildByID("pcp-menu")->getChildByID("kevadroz.practicecheckpointpermanence/switcher_scale_menu")->getChildByType<Slider*>(0)->setValue(2.f / 11.f);
            this->m_fields->pcpmod->setSavedValue("switcherMenuPositionX", 50.f);
            this->m_fields->pcpmod->setSavedValue("switcherMenuPositionY", this->m_fields->size.height - 50.f);
            this->m_fields->pcpmod->setSavedValue("switcherMenuScale", 0.75f);
        }
    }

    // switch status between original and pcpmod
    // @param move if yes, the menus below will both move to a destination
    void setMenu(bool move) {
        bool ori = !this->m_fields->in_prev && !this->m_fields->pcp;
        bool pcp = !this->m_fields->in_prev && this->m_fields->pcp;
        if (move) {
            this->m_mainLayer->getChildByID("ori-menu")->runAction(CCEaseExponentialOut::create(CCMoveTo::create(0.3,
                ccp(this->m_fields->size.width / 2, this->m_fields->size.height / 4 - 10.f - this->m_fields->in_prev * 110.f))));
            this->m_mainLayer->getChildByID("pcp-menu")->runAction(CCEaseExponentialOut::create(CCMoveTo::create(0.3,
                ccp(this->m_fields->size.width / 2, this->m_fields->size.height / 4 - 10.f - this->m_fields->in_prev * 110.f))));
        }

        this->m_mainLayer->getChildByID("ori-menu")->runAction(CCEaseExponentialOut::create(CCScaleTo::create(0.3, ori)));
        this->m_mainLayer->getChildByID("pcp-menu")->runAction(CCEaseExponentialOut::create(CCScaleTo::create(0.3, pcp)));

        if (ori)
            this->m_mainLayer->getChildByID("ori-menu")->setVisible(true);
        else
            this->m_mainLayer->getChildByID("ori-menu")->runAction(CCSequence::create(
                CCDelayTime::create(0.3),
                CallFuncExt::create([this] () { this->m_mainLayer->getChildByID("ori-menu")->setVisible(false); }),
                nullptr
            ));

        if (pcp)
            this->m_mainLayer->getChildByID("pcp-menu")->setVisible(true);
        else
            this->m_mainLayer->getChildByID("pcp-menu")->runAction(CCSequence::create(
                CCDelayTime::create(0.3),
                CallFuncExt::create([this] () { this->m_mainLayer->getChildByID("pcp-menu")->setVisible(false); }),
                nullptr
            ));
    }

    void onClose(CCObject* obj) override {
        this->m_fields->in_prev = !this->m_fields->in_prev;
        if (!this->m_fields->in_prev) {
            this->Transition(true, false);
        }
        else {
            this->runAction(CCSequence::create(
                CallFuncExt::create([this] () { this->Transition(false, true); this->m_fields->map->helpTransition(false); }),
                CCDelayTime::create(0.3),
                CallFuncExt::create([this, obj] () { this->SetupTriggerPopup::onClose(obj); }),
                nullptr
            ));
        }
    }

    void keyBackClicked() override {
        this->m_fields->in_prev = !this->m_fields->in_prev;
        if (!this->m_fields->in_prev) {
            this->Transition(true, false);
        }
        else {
            this->runAction(CCSequence::create(
                CallFuncExt::create([this] () { this->Transition(false, true); this->m_fields->map->helpTransition(false); }),
                CCDelayTime::create(0.3),
                CallFuncExt::create([this] () { this->SetupTriggerPopup::keyBackClicked(); }),
                nullptr
            ));
        }
    }
};