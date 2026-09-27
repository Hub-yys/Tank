#ifndef TANK_SHOP_H
#define TANK_SHOP_H

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

#include "common/PlayerBuild.h"
#include "prop/Prop.h"

/**
 * 功能: 「积分商店」：每关打完之后弹出，用**累计积分**当钱买永久成长。
 *
 *       版面：商品卡片按 4 列网格排（行数随商品数量变化，最多 2 行 8 张）。
 *       每张卡片从上到下竖着排：
 *           ① 商品图标
 *           ② 商品名
 *           ③ 一行小字：单价 / 已购买 / 第 N 关结束后解锁
 *           ④ 数量控件   [−] [MIN] [ 输入框 ] [+] [MAX]
 *           ⑤ 一行小字：当前数值 · 还能买几件
 *       底部是合计分数与**「购买并继续下一关」**按钮 —— 购物车式：
 *       一次结算所有卡片上的数量（扣 单价 × 数量 的总和），买完直接进下一关。
 *
 *       机型是**一档一张卡**（需求）：
 *         · 每开放一档新机型，商店里就多出对应的商品栏
 *         · 只能一档一档往上买 —— 前面的机型没买，后面的栏是灰的、点不动
 *         · 已购买的那一档灰显，不可重复购买（卡片保留，让玩家看到成长轨迹）
 *         · 每买一档全属性 +1 级（机型Ⅴ 那档 +2）：生命 / 攻击力 / 移速 / 攻速 / 防御力
 *
 *       数量规则：
 *         · MIN = 0（清零）      · MAX = 当前买得起且没满级的最大数量
 *         · 输入框可以直接敲数字，超过上限自动夹紧
 *         · 数量受"积分余额"与"满级上限"双重限制，所以合计永远不会超支
 *
 *       操作：
 *         ↑↓←→ / W A S D   选卡片     数字键 直接输入数量    Backspace 删一位
 *         鼠标点 − / MIN / + / MAX     回车 / 点按钮 购买并继续     Esc 不买直接继续
 * 作者: yys
 */
class Shop {

public:
    // 返回值：CONTINUE=继续打下一关；QUIT=窗口被关掉（整局结束）
    enum Action { CONTINUE = 0, QUIT = -1 };

    /**
     * 功能: 构造商店界面（标题、按钮、四套机型与四个道具图标等静态内容一次备好）
     * 参数: 无
     * 返回: 无
     * 作者: yys
    **/
    Shop();

    /**
     * 功能: 运行商店循环（阻塞，直到结算/跳过或关闭窗口）
     * 参数: window 目标窗口; score 累计积分（**按引用**：结算时扣它）;
     *       buff 道具增益（按引用：攻击力/移速/攻速买到几级就加几级）;
     *       build 商店买来的底子（按引用：机型 / 额外生命 / 机型带来的全属性加成）;
     *       clearedLevel 刚打完的是第几关（决定哪些机型已经开放，也用于标题显示）
     * 返回: Action CONTINUE=继续下一关；QUIT=窗口被关掉
     * 作者: yys
    **/
    int run(sf::RenderWindow& window, int& score, PlayerBuff& buff, PlayerBuild& build,
            int clearedLevel);

private:
    // 商品：机型**逐档**列（每档一张卡），后面是四个可累加的属性
    enum Item {
        ITEM_MODEL2 = 0, // 机型 II（买下的第 1 档，解锁技能 Q）
        ITEM_MODEL3,     // 机型 III（Q 强化）
        ITEM_MODEL4,     // 机型 IV（解锁大招 R）
        ITEM_MODEL5,     // 机型 V（全属性 +2、冷却大幅缩短）
        ITEM_HEALTH,     // 生命值
        ITEM_DAMAGE,     // 攻击力
        ITEM_MOVE,       // 移动速度
        ITEM_FIRE,       // 攻击速度
        ITEM_COUNT
    };

    // 机型商品区间（ITEM_MODEL2 ~ ITEM_MODEL5）
    static constexpr int MODEL_ITEM_FIRST = ITEM_MODEL2;
    static constexpr int MODEL_ITEM_LAST = ITEM_MODEL5;

    /** 这个商品是不是"机型"（机型有单独的一套规则：逐档买、买了就灰） */
    static bool isModelItem(int item) {
        return item >= MODEL_ITEM_FIRST && item <= MODEL_ITEM_LAST;
    }

    /** 机型商品 → 机型档位（ITEM_MODEL2 → 1，对应 PlayerBuildInfo 里的下标） */
    static int modelTierOf(int item) { return item - MODEL_ITEM_FIRST + 1; }

    // 一张卡片里的 5 个数量控件（从左到右）
    enum Ctrl {
        CTRL_MINUS = 0, // −1
        CTRL_MIN,       // 清零
        CTRL_INPUT,     // 输入框（直接敲数字）
        CTRL_PLUS,      // +1
        CTRL_MAX,       // 拉到买得起的最大值
        CTRL_COUNT
    };

    // 一件商品此刻的状态
    struct Offer {
        bool maxed = false;       // 已满级（只对可累加的属性有意义）
        bool purchased = false;   // 机型：已经买过这一档了
        bool orderLocked = false; // 机型：前面的机型还没买，轮不到这一档
        bool levelLocked = false; // 机型：还没到解锁关卡
        int unlockLevel = 0;      // 解锁关卡（levelLocked 时用于提示）
        int price = 0;            // 单价
        int cap = 0;              // 还能再买几件（满级上限）
        int maxQty = 0;           // MAX 会设成的数量（cap 与余额取小）
    };

    // —— 整层面板 ——
    static constexpr float PANEL_X = 60.f;
    static constexpr float PANEL_Y = 40.f;
    static constexpr float PANEL_W = 2180.f;
    static constexpr float PANEL_H = 1240.f;
    static constexpr float TITLE_Y = 108.f;
    static constexpr float SUBTITLE_Y = 176.f;

    // —— 卡片网格：4 列（最多 8 件商品 → 最多 2 行；行内不满时居中）——
    static constexpr int COLS = 4;
    static constexpr float CARD_W = 505.f;
    static constexpr float CARD_H = 424.f;
    static constexpr float CARD_GAP_X = 30.f;
    static constexpr float CARD_GAP_Y = 26.f;
    static constexpr float GRID_TOP = 226.f;     // 网格区上沿（标题下方）
    static constexpr float GRID_BOTTOM = 1098.f; // 网格区下沿（底部提示行上方）
    // —— 卡片内部 ——
    static constexpr float ICON_CY_OFF = 76.f;   // 图标中心相对卡片上边的偏移
    static constexpr float ICON_PX = 100.f;      // 图标显示边长
    static constexpr float NAME_Y_OFF = 154.f;   // 商品名中心
    static constexpr float PRICE_Y_OFF = 198.f;  // 单价小字
    static constexpr float CTRL_CY_OFF = 272.f;  // 数量控件中心
    static constexpr float CTRL_H = 62.f;
    static constexpr float CTRL_BTN_W = 64.f;    // 4 列网格比原来窄，控件同步缩小
    static constexpr float CTRL_INPUT_W = 108.f;
    static constexpr float CTRL_GAP = 10.f;
    static constexpr float HINT_Y_OFF = 338.f;   // 卡片底部小字

    // —— 底部：一行提示（有反馈显示反馈，否则显示操作提示）+ 合计 + 按钮 ——
    static constexpr float BOTTOM_LINE_Y = 1128.f;
    static constexpr float TOTAL_Y = 1170.f;
    static constexpr float BTN_W = 560.f;
    static constexpr float BTN_H = 78.f;
    static constexpr float BTN_Y = 1194.f;
    static constexpr float MSG_SECONDS = 2.4f;

    int cursor = 0;                          // 当前选中的卡片（slots 的下标）
    int clearedLevel = 1;                    // 刚打完的是第几关
    std::vector<int> slots;                  // 本关商店实际展示的商品（顺序 = 网格顺序）
    int qty[ITEM_COUNT] = {};                // 各商品的已选数量（按商品存，与展示顺序无关）
    std::string message;                     // 一行反馈（绿字=成功 / 红字=失败）
    bool messageOk = false;
    float messageTimer = 0.f;

    // —— 静态素材 ——
    sf::Texture titleTexture;
    sf::Texture hintTexture;                 // 底部操作提示
    sf::Texture buttonTexture;               // 「购买并继续下一关」
    sf::Texture nameTextures[ITEM_COUNT];    // 商品名
    sf::Texture ctrlLabel[4];                // 控件上的字：− / MIN / + / MAX
    sf::Texture modelTextures[PlayerBuildInfo::MODEL_COUNT]; // 各档机型贴图（当图标用）
    sf::Texture propTextures[4];             // 四个道具图标

    // —— 动态文字缓存（内容变了才重建；GDI+ 每帧重建会很卡）——
    std::string renderedSubtitle;
    sf::Texture subtitleTexture;
    std::string renderedPrice[ITEM_COUNT];
    sf::Texture priceTextures[ITEM_COUNT];
    std::string renderedHint[ITEM_COUNT];
    sf::Texture hintTextures[ITEM_COUNT];
    std::string renderedQty[ITEM_COUNT];
    sf::Texture qtyTextures[ITEM_COUNT];
    std::string renderedTotal;
    sf::Texture totalTexture;
    std::string renderedMessage;
    sf::Texture messageTexture;

    sf::Sprite sprite;
    sf::RectangleShape overlay;
    sf::RectangleShape panel;
    sf::RectangleShape cardBg;
    sf::RectangleShape ctrlBg;
    sf::RectangleShape buttonBg;

    /**
     * 功能: 重算本次要展示的商品列表：
     *       机型 = 已买下的档 + 已经开放的档（未开放的档商店里根本不出现），
     *       然后接上四个可累加属性。每次进商店算一次
     * 参数: build 当前成果; clearedLevel 刚打完的关卡
     * 返回: void
     * 作者: yys
    **/
    void rebuildSlots(const PlayerBuild& build, int clearedLevel);

    /**
     * 功能: 第 index 张卡片的矩形（index 是 slots 的下标；行内不满时居中）
     * 参数: index 卡片下标 0 ~ slots.size()-1
     * 返回: sf::FloatRect
     * 作者: yys
    **/
    sf::FloatRect cardRect(int index) const;

    /**
     * 功能: 某张卡片里第 ctrl 个数量控件的矩形
     *       （机型卡只画 − / 输入框 / + 三个，按三槽居中）
     * 参数: index 卡片下标; ctrl 控件下标
     * 返回: sf::FloatRect
     * 作者: yys
    **/
    sf::FloatRect ctrlRect(int index, int ctrl) const;

    /**
     * 功能: 鼠标落在哪张卡片的哪个控件上
     * 参数: p 逻辑坐标; outCtrl 输出控件下标（-1=没落在控件上）
     * 返回: int 卡片下标（slots 的下标）；-1=没落在任何卡片上
     * 作者: yys
    **/
    int cardAt(const sf::Vector2f& p, int& outCtrl) const;

    /**
     * 功能: 商品名（机型卡带上档位，如「坦克机型 II」）
     * 参数: index 商品下标
     * 返回: std::string
     * 作者: yys
    **/
    std::string itemName(int index) const;

    /**
     * 功能: 商品单价（机型按档位查价格表，属性用 GameConfig 里的常量）
     * 参数: item 商品
     * 返回: int 单价
     * 作者: yys
    **/
    static int priceOf(int item);

    /**
     * 功能: 算出某件商品此刻的状态（价格 / 可买数量 / 锁没锁）
     *       （MAX 会把其它卡片已选的花费算进去）
     * 参数: item 商品; score 当前积分; buff/build 当前成果
     * 返回: Offer
     * 作者: yys
    **/
    Offer offerFor(int item, int score, const PlayerBuff& buff, const PlayerBuild& build) const;

    /**
     * 功能: 一行小字：单价 / 已购买 / 第 N 关结束后解锁 / 需先买 XX
     * 参数: item 商品; off 该商品状态
     * 返回: std::string
     * 作者: yys
    **/
    std::string priceTextFor(int item, const Offer& off) const;

    /**
     * 功能: 卡片底部小字：当前数值 / 全属性加成 / 为什么不能买
     * 参数: item 商品; off 状态; buff/build 当前成果
     * 返回: std::string
     * 作者: yys
    **/
    std::string hintTextFor(int item, const Offer& off, const PlayerBuff& buff,
                            const PlayerBuild& build) const;

    /**
     * 功能: 把某张卡片的数量夹到 [0, maxQty]（改完立刻调用，保证合计不超支）
     * 参数: item 商品下标; score/buff/build 当前状态
     * 返回: void
     * 作者: yys
    **/
    void clampQty(int item, int score, const PlayerBuff& buff, const PlayerBuild& build);

    /**
     * 功能: 购物车结算：按各卡片数量一次买下并扣分；买不起只弹提示、不落账
     *       机型：把 modelIndex 推到买下的那一档，并累加全属性加成
     * 参数: score/buff/build 按引用; outSpent 输出本次花了多少分
     * 返回: bool true=结算成功（可以进下一关）
     * 作者: yys
    **/
    bool checkout(int& score, PlayerBuff& buff, PlayerBuild& build, int& outSpent);

    /**
     * 功能: 重建那些内容变了的文字纹理
     * 参数: score/buff/build 当前状态
     * 返回: void
     * 作者: yys
    **/
    void refreshDynamic(int score, const PlayerBuff& buff, const PlayerBuild& build);

    /**
     * 功能: 显示一行反馈（绿字=成功，红字=失败），MSG_SECONDS 秒后自动消失
     * 参数: text 文字; ok 是否成功
     * 返回: void
     * 作者: yys
    **/
    void say(const std::string& text, bool ok);

    /**
     * 功能: 买不了时给出**具体原因**（已买过 / 关卡没到 / 顺序未到 / 满级 / 积分不足）——
     *       以前无论哪种情况都喊"满级"，玩家看不懂为什么点不动
     * 参数: item 商品; off 该商品状态
     * 返回: void
     * 作者: yys
    **/
    void sayWhyNot(int item, const Offer& off);

    /**
     * 功能: 按原比例把图标缩放到 ICON_PX 以内画出来（tint 用于"已购买"的灰显）
     * 参数: window 目标窗口; tex 贴图; cx/cy 中心; tint 叠加色
     * 返回: void
     * 作者: yys
    **/
    void drawIcon(sf::RenderWindow& window, const sf::Texture& tex, float cx, float cy,
                  sf::Color tint = sf::Color::White);

    void draw(sf::RenderWindow& window, int score, const PlayerBuff& buff,
              const PlayerBuild& build);

    void drawText(sf::RenderWindow& window, const sf::Texture& tex, float cx, float cy,
                  sf::Color color = sf::Color::White);
    void drawTextLeft(sf::RenderWindow& window, const sf::Texture& tex, float leftX, float cy,
                      sf::Color color = sf::Color::White);
    void drawTextRight(sf::RenderWindow& window, const sf::Texture& tex, float rightX, float cy,
                       sf::Color color = sf::Color::White);

    /**
     * 功能: 加载一张贴图（先试项目绝对路径，再退回相对路径）
     * 参数: tex 输出纹理; path 相对路径（如 img/prop/prop1.png）
     * 返回: bool true=成功
     * 作者: yys
    **/
    static bool loadTexture(sf::Texture& tex, const std::string& path);
};

#endif //TANK_SHOP_H
