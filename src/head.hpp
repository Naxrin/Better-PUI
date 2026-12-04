#include <Geode/Geode.hpp>

using namespace geode::prelude;

const auto gm = GameManager::sharedState();

// for CV button use
std::string dumpButtonConfig(UIButtonConfig const &config);
bool loadButtonConfig(UIButtonConfig &config, std::string const &raw);

class PauseLayer;

// where is PauseLayer::get()?
PauseLayer* findPauseLayer();

// single value signal
// using unique index system
struct Signal : public Event<Signal, bool(int, float)> {
    using Event :: Event;
};

// position tuple signal
// posted when a node is dragged
struct PosSignal : public Event<PosSignal, bool(int, CCPoint)> {
    using Event :: Event;
};

// a menu bundle to set position in two inputs
class PosInputBundle : public CCMenu {
protected:
    // labels
    CCLabelBMFont* m_labelX, * m_labelY;
    // the inputers
    TextInput* m_inputX, * m_inputY;
    // setting listener
    ListenerHandle m_radio;
    // init
    bool init() override;
public:
    // direct set its value
    void setValue(const CCPoint &pos);
    void setEnabled2(bool enabled) {
        this->m_inputX->setEnabled(enabled);
        this->m_inputY->setEnabled(enabled);
    }
    // create it
    static PosInputBundle* create() {
        auto node = new PosInputBundle();
        if (node && node->init()) {
            node->autorelease();
            return node;
        };
        CC_SAFE_DELETE(node);
        return nullptr;
    }
};

// a bundle that contains a positive value
class InputSliderBundle : public CCMenu {
protected:
    // range
    float min, max;
    // precision
    int accu;
    // if the value should never overflow
    bool force;

    CCLabelBMFont* m_label;
    TextInput* m_input;
    Slider* m_slider;
    //setting listener
    ListenerHandle m_radio;
    // init
    bool init(const char* title, float min, float max, int accu);
    // slider
    void onSlider(CCObject* sender);
public:
    // set the inner value of inputer and slider
    void setValue(float val);
    // create it
    // @param title text label
    // @param min mininum value
    // @param max maxinum value
    // @param accu accuracy, zero for int
    static InputSliderBundle* create(const char* title, float min, float max, int accu) {
        auto node = new InputSliderBundle();
        if (node && node->init(title, min, max, accu)) {
            node->autorelease();
            return node;
        };
        CC_SAFE_DELETE(node);
        return nullptr;
    }
};

class PreviewFrame : public CCLayer {
protected:
    // grid
    CCSprite* m_border, * m_grid;
    // vector to fade
    std::vector<CCLayerColor*> hori, vert;
    // setting listener
    ListenerHandle m_radio, m_radioHori, m_radiooVert;
    // init
    virtual bool init() override;
public:
    // change the density of grid
    void reGridX(bool visible);
    void reGridY(bool visible);
    // fade the grid line
    virtual void helpTransition(bool in);
    // set visibility of inner grid line
    void setGridVisibility(bool visible);
};

class PracticePreviewFrame : public PreviewFrame {
protected:
    // target node;
    CCSprite* m_target;
    // target sprites
    CCSprite* m_sprL, * m_sprR;

    // init
    bool init() override;
    // detect the node should be dragged or not, elsewise quit preview
    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override;
    // drag node and post position signal
    void ccTouchMoved(CCTouch* touch, CCEvent* event) override;
    // snap or not
    void ccTouchEnded(CCTouch* touch, CCEvent* event) override;
public:
    // also fade the two sprites
    void helpTransition(bool in) override;
    // place the node somewhere with action
    void placeNode(const CCPoint& pos);
    // set the node's opacity with action
    void alphaNode(GLubyte opacity, float d = 0);
    // create it
    static PracticePreviewFrame* create() {
        auto node = new PracticePreviewFrame();
        if (node && node->init()) {
            node->autorelease();
            return node;
        };
        CC_SAFE_DELETE(node);
        return nullptr;
    }
};

class PlatformPreviewFrame : public PreviewFrame {
protected:
    // generated as preview
    bool preview;
    // current ID (zero for single mode)
    int current;
    // activated
    bool activate;
    // target node;
    GJUINode* p1mNode, * p2mNode,* p1jNode,* p2jNode;
    // init the five gjuinodes
    bool init(bool preview);
    // for dual mode, detect the current node is dragged or not, then the other nodes, elsewise quit preview
    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override;
    // drag the node and post position signal
    void ccTouchMoved(CCTouch* touch, CCEvent* event) override;
    // snap or not
    void ccTouchEnded(CCTouch* touch, CCEvent* event) override;
    // update a node with animated transforms, only used by updateState(tag)
    void updateState(GJUINode* node, const UIButtonConfig &config, float d = 0);
public:
    // get the tag of the node being edited (zero for single mode)
    int getCurrentTag();
    // switch between single mode and dual mode
    void switchDual();
    // get target node as GJUINode class
    GJUINode* getTargetNode(int tag);
    // fade the visible nodes
    void helpTransition(bool in) override;
    // update the state of a node
    void updateState(int tag, const UIButtonConfig &config, float d = 0);
    // set position of target node with action
    void placeNode(int tag, const CCPoint& pos, float d = 0);
    void placeNode(GJUINode* node, const CCPoint& pos, float d = 0);
    // set opacity of target node with action
    void alphaNode(int tag, GLubyte opacity, float d = 0);
    void alphaNode(GJUINode* node, GLubyte opacity, float d = 0);
    // set scale of target node with action
    void scaleNode(int tag, float scale, float d = 0);
    void scaleNode(GJUINode* node, float scale, float d = 0);
    // set node radius
    void radiusNode(int tag, float r, float d = 0);
    void radiusNode(GJUINode* node, float r, float d = 0);
    // create it
    // @param preview if this frame is shown as preview
    static PlatformPreviewFrame* create(bool preview) {
        auto node = new PlatformPreviewFrame();
        if (node && node->init(preview)) {
            node->autorelease();
            return node;
        };
        CC_SAFE_DELETE(node);
        return nullptr;
    }
};

class SlotFrame : public CCMenu {
protected:
    // dual
    bool dual;
    // in preview
    bool showing;
    // really has data or is empty
    bool real = true;
    // raw string of this config
    std::string* raw;
    // screen size
    const CCSize size = CCDirector::sharedDirector()->getWinSize();
    // bg
    CCLayerColor* bg;
    // button config
    CCLabelBMFont* titleLabel;
    CCLabelBMFont* descLabel;
    CCMenuItemSpriteExtra* prevBtn;
    CCMenuItemSpriteExtra* saveBtn;
    CCMenuItemSpriteExtra* loadBtn;
    // setting listener
    ListenerHandle m_radio, m_radioSlot;
    // init
    bool init(int nametag);
    // parse
    void parseSingleBtn(UIButtonConfig &config, std::string raw);
    // dump
    std::string dumpSingleBtn(UIButtonConfig const &config);
    // parse from string
    void parse();
    // change a desc label
    // I do this cuz cocos logic in setString with \n is terrible
    void refreshDescLabel();
public:
    // config
    UIButtonConfig p1m, p2m, p1j, p2j;
    // jumpL
    bool jumpL;
    // set dual status
    void setDualStatus(bool dual);
    // preview this config
    void onPreview(CCObject*);
    // resume
    void resume();
    // dump current to slot
    void onSave(CCObject*);
    // apply to curreent
    void onApply(CCObject*);
    // create
    static SlotFrame* create(int nametag) {
        auto node = new SlotFrame();
        if (node && node->init(nametag)) {
            node->autorelease();
            return node;
        };
        CC_SAFE_DELETE(node);
        return nullptr;
    }
};