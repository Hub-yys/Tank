# -*- coding: utf-8 -*-
"""生成开始界面的美术素材（像素风，全部用游戏内已有的 8-bit 素材拼装）。

产出：
  img/ui/menu-bg.png      整屏背景（2300×1320）：夜空 + 城墙剪影 + 暖色柔光
  img/ui/menu-title.png   标题插画（1800×440，透明底）：玩家坦克居中，两侧敌方坦克，
                          底下一排砖墙，配上弹道、火花与柔光

设计原则：
  · 一切放大都用 NEAREST，保持硬边像素颗粒，跟游戏内素材同一套画风
  · 背景压得很暗（菜单文字要能看清），亮的部分只留在标题插画那一带
  · 柔光在 1/8 画布上逐像素算完再 NEAREST 放大 —— 圆形衰减 + 量化色阶，
    既不会露出方框边界，又天然带着像素画的分层感
  · 素材不足的地方（星星、弹道、柔光）用程序画，尺寸也按像素格对齐

用法：python tools/make_menu_art.py
"""
import random
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'img' / 'ui'

LOGIC_W, LOGIC_H = 2300, 1320     # 游戏逻辑分辨率

random.seed(20260918)              # 固定种子：重画结果一致


# ─────────────────────────── 小工具 ───────────────────────────

def load(rel):
    return Image.open(ROOT / rel).convert('RGBA')


def up(img, k):
    """最近邻放大，保住像素颗粒"""
    return img.resize((img.width * k, img.height * k), Image.NEAREST)


def dim(img, k):
    """整体压暗（保留 alpha）"""
    out = img.copy()
    px = out.load()
    for y in range(out.height):
        for x in range(out.width):
            r, g, b, a = px[x, y]
            px[x, y] = (int(r * k), int(g * k), int(b * k), a)
    return out


def pixel_glow(size, center, radius, color, peak, steps=24, scale=2):
    """像素风柔光：小画布逐像素算圆形衰减 → 量化色阶 → NEAREST 放大。

    直接在原尺寸逐像素会慢得离谱，而且用 PIL 的 radial_gradient 会留下**方形边界**
    （它本身就是正方形渐变），所以在 1/8 画布上算再放大。
    """
    w, h = size
    sw, sh = max(1, w // scale), max(1, h // scale)
    small = Image.new('RGBA', (sw, sh), (0, 0, 0, 0))
    px = small.load()
    cx, cy, r = center[0] / scale, center[1] / scale, radius / scale
    q = peak / steps                     # 色阶步长
    rr = r * r
    for y in range(sh):
        dy = y - cy
        for x in range(sw):
            dx = x - cx
            d2 = dx * dx + dy * dy
            if d2 >= rr:
                continue
            t = 1.0 - (d2 ** 0.5) / r
            a = int(peak * t * t)
            if a < q:
                continue
            px[x, y] = color + (int(a / q) * int(q),)
    return small.resize((w, h), Image.NEAREST)


def star_grid(draw, w, max_y, count, bright=(255, 255, 255), size_max=3):
    for _ in range(count):
        s = random.choice([1, 1, 1, 1, 2, 2, size_max])
        x = random.randrange(0, w - s)
        y = random.randrange(0, max_y)
        draw.rectangle([x, y, x + s - 1, y + s - 1],
                       fill=bright + (random.randint(35, 130),))


# ───────────────────────── 背景：夜空 + 城墙剪影 ─────────────────────────

def make_background():
    bg = Image.new('RGBA', (LOGIC_W, LOGIC_H), (8, 8, 13, 255))

    # ① 标题那一带的暖色柔光（把视线引上去，很淡）
    bg.alpha_composite(pixel_glow((LOGIC_W, LOGIC_H), (LOGIC_W // 2, 240), 1050,
                                  (255, 186, 90), 24))

    draw = ImageDraw.Draw(bg)

    # ③ 星点：上半屏密、下半屏稀，另加一层偏冷的星
    star_grid(draw, LOGIC_W, int(LOGIC_H * 0.60), 300)
    star_grid(draw, LOGIC_W, int(LOGIC_H * 0.92), 70, bright=(185, 200, 255), size_max=2)

    # ④ 最底下一排城墙剪影（砖墙平铺，压暗到 45%）
    wall = dim(up(load('img/map/wall.png'), 5), 0.38)       # 40×40
    base_y = LOGIC_H - wall.height
    for i in range(LOGIC_W // wall.width + 1):
        bg.alpha_composite(wall, (i * wall.width, base_y))
    # 城墙上沿压一道暗影，让它看起来有厚度
    bg.alpha_composite(Image.new('RGBA', (LOGIC_W, 8), (0, 0, 0, 160)), (0, base_y - 8))

    bg.convert('RGB').save(OUT / 'menu-bg.png')
    print('menu-bg.png     %d 字节' % (OUT / 'menu-bg.png').stat().st_size)


# ───────────────────── 标题插画：坦克对峙（透明底） ─────────────────────

def make_title():
    W, H = 1800, 440
    art = Image.new('RGBA', (W, H), (0, 0, 0, 0))

    # ① 柔光：让标题带上"发光"的感觉
    art.alpha_composite(pixel_glow((W, H), (W // 2, H // 2), 860, (255, 186, 80), 52))

    draw = ImageDraw.Draw(art)
    star_grid(draw, W, 230, 60)

    # ② 基座：两行砖墙，只留中间一段（铺满整屏会把它切成上下两半，太抢眼）
    wall = up(load('img/map/wall.png'), 6)                  # 48×48
    ground_y = H - wall.height * 2
    wall_span = 1200                                        # 居中这一段
    x0 = (W - wall_span) // 2
    for row in range(2):
        for i in range(wall_span // wall.width + 1):
            art.alpha_composite(wall, (x0 + i * wall.width, ground_y + row * wall.height))

    # ③ 三辆坦克站在墙上（玩家居中、个头最大，两侧各一辆敌车）
    player = up(load('img/player/p1/p1_0_0.png'), 14)       # 13×13 → 182×182
    enemy_l = up(load('img/enemy/e1_0_0.png'), 10)          # 13×15 → 130×150
    enemy_r = up(load('img/enemy/e2_0_0.png'), 10)

    def stand(img, center_x):
        art.alpha_composite(img, (center_x - img.width // 2, ground_y - img.height))

    stand(enemy_l, 545)
    stand(enemy_r, 1255)
    stand(player, 900)

    # ④ 双向弹道：两颗子弹从两侧敌车炮口飞向中间（点逐段变小、变暗）
    bullet = up(load('img/bullet/bullet.png'), 7)           # 3×4 → 21×28
    # 走平线：从敌车侧面横着飞向玩家坦克，比斜着往上飞更能看出在交火
    for origin_x, step in ((545, 40), (1255, -40)):
        y = ground_y - 78
        for t in range(5):
            x = origin_x + step * (t + 1)
            s = 14 - t
            a = 250 - t * 26
            draw.rectangle([x - s // 2, y - s // 2, x + s // 2, y + s // 2],
                           fill=(255, 246, 214, a))
        art.alpha_composite(bullet, (origin_x + step - bullet.width // 2, y - bullet.height // 2))

    # ⑤ 玩家坦克的炮口火光 + 一发刚出膛的子弹
    muzzle = pixel_glow((170, 170), (85, 85), 78, (255, 214, 120), 132, steps=6, scale=3)
    art.alpha_composite(muzzle, (900 - 85, ground_y - player.height - 74))
    art.alpha_composite(bullet, (900 - bullet.width // 2, ground_y - player.height - 150))

    # ⑥ 两处击中火花（贴在两辆敌车的头顶）
    boom = load('img/effect/boom/boom1/boom1_3.png')
    for bx, k in ((545, 7), (1255, 7)):
        big = up(boom, k)
        art.alpha_composite(big, (bx - big.width // 2, ground_y - 150 - big.height + 26))

    art.save(OUT / 'menu-title.png')
    print('menu-title.png  %d 字节' % (OUT / 'menu-title.png').stat().st_size)


if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    make_background()
    make_title()
    for n in ('menu-bg.png', 'menu-title.png'):
        im = Image.open(OUT / n)
        print('  %-16s %s %s' % (n, im.size, im.mode))
