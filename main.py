import math
import os

import pygame

SIZE = (1200, 800)
CENTER, GROUND = 600, 740
BEACON = (CENTER, 157)
# Rows give the outside half-width of the ironwork at each height.
PROFILE = [
    (155, 10), (205, 13), (260, 15), (325, 19), (390, 24),
    (450, 31), (516, 43), (555, 56), (592, 71), (629, 85),
    (663, 99), (702, 113), (GROUND, 123),
]
HOUSES = [(120, 83, 48), (212, 70, 36), (307, 86, 59),
          (790, 81, 47), (890, 66, 36), (994, 94, 58)]
LIGHT_COLORS = [(255, 208, 96), (255, 250, 231)]


def draw_background(night):
    image = pygame.Surface(SIZE)
    top, bottom = ((8, 12, 24), (22, 34, 58)) if night else (
        (93, 166, 223), (226, 222, 192)
    )
    for y in range(SIZE[1]):
        color = tuple(round(a + (b - a) * y / 799) for a, b in zip(top, bottom))
        pygame.draw.line(image, color, (0, y), (SIZE[0], y))

    pygame.draw.circle(image, (210, 95, 45) if night else (255, 224, 153),
                       (1010, 155), 65, 2)
    pygame.draw.circle(image, (245, 248, 255) if night else (255, 243, 198),
                       (1010, 155), 56)
    return image


def draw_houses(night):
    image = pygame.Surface(SIZE, pygame.SRCALPHA)
    wall, roof, ground = ((27, 34, 51), (18, 24, 39), (15, 20, 32)) if night else (
        (179, 163, 145), (108, 108, 120), (136, 133, 115)
    )
    for x, width, height in HOUSES:
        top = GROUND - height
        pygame.draw.rect(image, wall, (x, top, width, height))
        pygame.draw.polygon(image, roof, [
            (x - 3, top), (x + 11, top - 17),
            (x + width - 10, top - 17), (x + width + 3, top),
        ])
        for offset in range(13, width - 8, 19):
            pygame.draw.rect(image, roof, (x + offset, top + 12, 7, 10))
    pygame.draw.rect(image, ground, (0, GROUND, SIZE[0], SIZE[1] - GROUND))
    return image


def half_width(y):
    for (y0, w0), (y1, w1) in zip(PROFILE, PROFILE[1:]):
        if y0 <= y <= y1:
            return w0 + (w1 - w0) * (y - y0) / (y1 - y0)
    return PROFILE[0][1] if y < PROFILE[0][0] else PROFILE[-1][1]


def draw_tower(night):
    image = pygame.Surface(SIZE, pygame.SRCALPHA)
    iron, edge, shadow = ((177, 114, 48), (239, 179, 88), (91, 53, 35)) if night else (
        (117, 91, 69), (163, 131, 98), (78, 62, 57)
    )

    # The upper shaft is one lattice. Below the second deck it splits into piers.
    def bands(y):
        w = half_width(y)
        gap = max(0, (y - 516) * 0.41)
        return [(CENTER - w, CENTER + w)] if not gap else [
            (CENTER - w, CENTER - gap), (CENTER + gap, CENTER + w),
        ]

    rows = [155, *range(168, 516, 13), 516, *range(530, GROUND, 14), GROUND]
    for y0, y1 in zip(rows, rows[1:]):
        upper, lower = bands(y0), bands(y1)
        if len(upper) != len(lower):
            upper = [(upper[0][0], CENTER), (CENTER, upper[0][1])]
        for (left0, right0), (left1, right1) in zip(upper, lower):
            points = [(left0, y0), (right0, y0), (right1, y1), (left1, y1)]
            pygame.draw.polygon(image, shadow, points)
            pygame.draw.polygon(image, iron, points, 1)
            for a, b in [(0.0, 0.5), (0.5, 1.0)]:
                x0 = left0 + (right0 - left0) * a
                x1 = left0 + (right0 - left0) * b
                x2 = left1 + (right1 - left1) * a
                x3 = left1 + (right1 - left1) * b
                pygame.draw.aaline(image, iron, (x0, y0), (x3, y1))
                pygame.draw.aaline(image, edge, (x1, y0), (x2, y1))

    for side in (-1, 1):
        pygame.draw.lines(image, edge, False,
                          [(CENTER + side * w, y) for y, w in PROFILE], 3)
        pygame.draw.line(image, iron, (CENTER, 516), (CENTER + side * 92, GROUND), 3)
    arch = [(CENTER + 96 * math.cos(i * math.pi / 48),
             GROUND - 94 * math.sin(i * math.pi / 48)) for i in range(49)]
    pygame.draw.lines(image, shadow, False, arch, 13)
    pygame.draw.lines(image, edge, False, arch, 5)
    pygame.draw.aalines(image, edge, False, arch)

    for y, width, height in [(205, 37, 9), (516, 102, 13), (629, 186, 15)]:
        x = CENTER - width // 2
        pygame.draw.rect(image, shadow, (x, y - height // 2, width, height))
        for post in range(x + 4, x + width - 2, 6):
            pygame.draw.line(image, iron, (post, y - height // 2), (post, y + height // 2))
        pygame.draw.line(image, edge, (x, y - height // 2), (x + width, y - height // 2), 2)
        pygame.draw.line(image, iron, (x, y + height // 2), (x + width, y + height // 2), 2)

    pygame.draw.polygon(image, iron, [(587, 159), (593, 147), (607, 147), (613, 159)])
    pygame.draw.rect(image, shadow, (588, 159, 24, 11))
    pygame.draw.line(image, edge, (588, 159), (612, 159), 2)
    pygame.draw.line(image, edge, (CENTER, 105), (CENTER, 147), 2)
    pygame.draw.circle(image, edge, (CENTER, 105), 2)
    return image


def draw_night_lights(screen, overlay, time, color):
    overlay.fill((0, 0, 0, 0))
    angle = -math.pi / 2 + 1.05 * math.sin(time * 0.65)
    for spread, alpha in [(0.044, 15), (0.025, 24), (0.010, 38)]:
        ends = [(BEACON[0] + 900 * math.cos(angle + side * spread),
                 BEACON[1] + 900 * math.sin(angle + side * spread)) for side in (-1, 1)]
        pygame.draw.polygon(overlay, (255, 229, 169, alpha), [BEACON, *ends])
    screen.blit(overlay, (0, 0))

    # Each bulb brightens at a different time; its center stays on the ironwork.
    for index, y in enumerate(range(172, 739, 9)):
        w = half_width(y)
        for side in (-1, 1):
            pulse = (0.5 + 0.5 * math.sin(time * 5 + index * 2.41 + side)) ** 8
            if pulse > 0.23:
                x = round(CENTER + side * w * 0.96)
                radius = 1 + round(2 * pulse)
                pygame.draw.circle(screen, color, (x, y), radius)
                if pulse > 0.87:
                    pygame.draw.line(screen, color, (x - 4, y), (x + 4, y))
                    pygame.draw.line(screen, color, (x, y - 4), (x, y + 4))


def main():
    os.environ["SDL_VIDEO_WINDOW_POS"] = "200,0"
    pygame.init()
    screen = pygame.display.set_mode(SIZE)
    pygame.display.set_caption("231003820")
    clock = pygame.time.Clock()
    layers = {night: (draw_background(night), draw_houses(night), draw_tower(night))
              for night in (True, False)}
    overlay = pygame.Surface(SIZE, pygame.SRCALPHA)
    night, light_color, time = True, 0, 0.0

    while True:
        time += clock.tick(60) / 1000
        for event in pygame.event.get():
            if event.type == pygame.QUIT or (
                event.type == pygame.KEYDOWN and event.key == pygame.K_ESCAPE
            ):
                pygame.quit()
                return
            if event.type == pygame.KEYDOWN and event.key == pygame.K_SPACE:
                night = not night
            if event.type == pygame.MOUSEBUTTONDOWN and event.button == 1 and night:
                x, y = event.pos
                if 105 <= y <= GROUND and abs(x - CENTER) <= half_width(y) + 7:
                    light_color = 1 - light_color

        sky, houses, tower = layers[night]
        screen.blit(sky, (0, 0))
        screen.blit(houses, (0, 0))
        screen.blit(tower, (0, 0))
        if night:
            draw_night_lights(screen, overlay, time, LIGHT_COLORS[light_color])
        pygame.display.flip()


if __name__ == "__main__":
    main()
