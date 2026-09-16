#ifndef TANK_ENEMY_H
#define TANK_ENEMY_H
#include <memory>
#include <string>
#include <vector>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics.hpp>

class EnemyTank {

public:
    // —— 敌方坦克类型（决定击杀得分）——
    //    普通坦克 100 分 / 精英坦克 300 分 / 首领坦克 500 分（见 getScoreValue）
    //    目前只做了普通坦克（e1/e2/e3 三种外观），精英/首领的贴图与属性还没加，
    //    所以刷新出来的都是普通坦克；以后新增类型时只要构造后调 setTankKind()，
    //    main.cpp 里的加分逻辑不用改
    enum class TankKind { Normal, Elite, Boss };

// 改为 protected：子类（NormalTank 等）需要访问精灵、纹理、位置才能换贴图
protected:
    sf::Sprite enemyTankSprite; //敌方坦克精灵
    sf::Texture enemyTankTexture; //坦克纹理
    float enemyTankSpeed = 500.f; //坦克移动速度（关卡难度可调，故不加 const）
    sf::Vector2f enemyTankPosition = {500.f,700.f}; //坦克的初始位置
    sf::Vector2f enemyTankDirection; //坦克的方向向量
    bool state = false; //敌方坦克的状态 false:死亡 true:存活
    const float scale = 10.f; //放大倍数
    sf::Vector2f scaledSize;  //缓存缩放后的实际尺寸
    float moveTimer = 0.f;    //换方向计时器（随机游走 AI）
    float shootTimer = 2.f;   //攻击频率（距离下一次开火还有多少秒）
    float shootIntervalMin = 1.5f; //开火间隔下限（秒，关卡难度可调）
    float shootIntervalMax = 3.5f; //开火间隔上限（秒，关卡难度可调）
    int health = 3; //生命值
    TankKind kind = TankKind::Normal; //坦克类型（默认普通，决定击杀得分）

    /**
     *功能: 用指定贴图与初始位置初始化坦克（供子类调用）
     *参数: texturePath 贴图路径; position 初始坐标
     *返回: void
     *作者: yys
    **/
    void initTank(const std::string& texturePath, sf::Vector2f position);

    /**
     *功能: 尝试加载贴图，相对路径失败时自动回退到项目根目录再试一次
     *参数: path 贴图路径
     *返回: bool 是否加载成功
     *作者: yys
    **/
    bool loadTextureWithFallback(const std::string& path);

public:
    /**
     *功能: 初始化敌方坦克（默认贴图 e1、默认初始位置），并置为存活状态
     *参数: 无
     *返回: 无
     *作者: yys
    **/
    explicit EnemyTank();

    /**
     *功能: 析构函数（多态基类必须有虚析构，否则通过基类指针删除子类会未定义行为）
     *参数: 无
     *返回: 无
     *作者: yys
    **/
    virtual ~EnemyTank() = default;

    /**
     *功能: 敌方坦克 AI：定时随机换方向并沿当前方向移动，撞到窗口边框时立即换方向
     *参数: window 窗口（用于钳制边界）; dateTime 帧间隔（秒）
     *返回: void
     *作者: yys
    **/
    void update(sf::RenderWindow& window,float dateTime);

    /**
     *功能: 随机发射子弹：按攻击间隔计时，倒计时到 0 时重置计时并返回 true
     *参数: dateTime 帧间隔（秒）
     *返回: bool 本帧是否应该发射一颗子弹
     *作者: yys
    **/
    bool shouldShoot(float dateTime);

    /**
     *功能: 把敌方坦克绘制到窗口（已死亡的不绘制）
     *参数: window 目标窗口
     *返回: void
     *作者: yys
    **/
    void draw(sf::RenderWindow& window);

    /**
     *功能: 防止敌方坦克越过窗口边框（场地边界），越界时钳制回边框内沿
     *参数: window 窗口
     *返回: void
     *作者: yys
    **/
    void preOverBorder(sf::RenderWindow& window);

    /**
     *功能: 获取敌方坦克当前的方向向量
     *参数: 无
     *返回: sf::Vector2f 方向向量
     *作者: yys
    **/
    sf::Vector2f getTankDirection();

    /**
     *功能: 获取敌方坦克当前的位置坐标
     *参数: 无
     *返回: sf::Vector2f 位置坐标
     *作者: yys
    **/
    sf::Vector2f getTankPositon();

    /**
     *功能: 获取敌方坦克的精灵（碰撞检测时用其包围盒）
     *参数: 无
     *返回: sf::Sprite 敌方坦克精灵的副本
     *作者: yys
    **/
    sf::Sprite getEnemyTankSprite();

    /**
     *功能: 销毁敌方坦克（状态置为死亡，死亡后不再移动/射击/绘制）
     *参数: 无
     *返回: void
     *作者: yys
    **/
    void destroy();

    /**
     *功能: 直接设置敌方坦克的位置（碰撞回退/指定出生点时用，与精灵同步）
     *参数: newPos 新的位置坐标
     *返回: void
     *作者: yys
    **/
    void setTankPosition(sf::Vector2f newPos);

    /**
     *功能: 获取敌方坦克的存活状态
     *参数: 无
     *返回: bool true:存活 false:死亡
     *作者: yys
    **/
    bool getEnemyTankState();

    /**
     *功能: 随机选一个方向（上/下/左/右）并旋转坦克朝向
     *参数: 无
     *返回: void
     *作者: yys
    **/
    void setRandomDirection();

    /**
     *功能: 获取敌方坦克当前生命值
     *参数: 无
     *返回: int 剩余生命值
     *作者: yys
    **/
    int getHealth();

    /**
     *功能: 扣除生命值，生命值扣到 0 时销毁坦克
     *参数: reduce 本次扣除的生命值
     *返回: void
     *作者: yys
    **/
    void setHealth(int reduce);

    /**
     *功能: 设置移动速度（关卡难度用：越靠后的关卡敌人跑得越快）
     *参数: speed 速度（像素/秒）
     *返回: void
     *作者: yys
    **/
    void setMoveSpeed(float speed);

    /**
     *功能: 设置生命值上限（关卡难度用：越靠后的关卡敌人越抗打）
     *参数: hp 生命值（玩家每发子弹扣 1，所以 hp 就是"要打几枪"）
     *返回: void
     *作者: yys
    **/
    void setMaxHealth(int hp);

    /**
     *功能: 设置射击间隔区间（关卡难度用：越靠后的关卡射得越密）
     *      shouldShoot 每次开火后在 [minSeconds, maxSeconds] 里随机取下一个间隔，
     *      所以传区间而不是定值，敌人的开火节奏不会像节拍器一样死板
     *参数: minSeconds 最短间隔（秒）; maxSeconds 最长间隔（秒）
     *返回: void
     *作者: yys
    **/
    void setShootIntervalRange(float minSeconds, float maxSeconds);

    /**
     *功能: 设置敌方坦克类型（普通/精英/首领，决定击杀得分）
     *参数: k 坦克类型
     *返回: void
     *作者: yys
    **/
    void setTankKind(TankKind k);

    /**
     *功能: 获取敌方坦克类型
     *参数: 无
     *返回: TankKind 坦克类型
     *作者: yys
    **/
    TankKind getTankKind() const;

    /**
     *功能: 击杀得分表：普通坦克 100 分，精英坦克 300 分，首领坦克 500 分
     *参数: 无
     *返回: int 击毁这只坦克应加的分数
     *作者: yys
    **/
    int getScoreValue() const;

    /**
     *功能: 按偏移量推开敌方坦克（碰撞分离用，推开后仍会钳制在窗口边框内）
     *参数: offset 位移偏移量; window 窗口（推开后需钳制边界）
     *返回: void
     *作者: yys
    **/
    void pushBy(sf::Vector2f offset, sf::RenderWindow& window);

    /**
     *功能: 解决敌方坦克之间的重叠，两两检测包围盒后沿重叠最小的轴互相推开
     *参数: tanks 敌方坦克容器; window 窗口（推开后需钳制边界）
     *返回: void
     *作者: yys
    **/
    static void resolveOverlap(std::vector<std::unique_ptr<EnemyTank>>& tanks, sf::RenderWindow& window);

    /**
     *功能: 解决敌方坦克与玩家坦克的重叠。玩家视为固定障碍物，只把敌方坦克
     *      沿重叠最小的轴推出玩家包围盒，并让其换方向，避免一直顶着玩家
     *参数: tanks 敌方坦克容器; playerBounds 玩家坦克的包围盒; window 窗口（推开后需钳制边界）
     *返回: void
     *作者: yys
    **/
    static void resolvePlayerOverlap(std::vector<std::unique_ptr<EnemyTank>>& tanks,
                                     const sf::FloatRect& playerBounds, sf::RenderWindow& window);
};


#endif //TANK_ENEMY_H
