import os
import math
import random
import sys

# ==========================================
# D. Window Configuration (Position: 200, 0)
# ==========================================
os.environ["SDL_VIDEO_WINDOW_POS"] = "200,0"

import pygame

pygame.init()

WIDTH, HEIGHT = 1200, 800
screen = pygame.display.set_mode((WIDTH, HEIGHT))
pygame.display.set_caption("231003820")  # Student ID as Window Title
clock = pygame.time.Clock()

# Neon Hologram Palette (Blade Runner 2049 Cyber-Noir)
NEON_PALETTE = [
    (255, 42, 133),   # Joi Magenta
    (0, 229, 255),    # Rain Cyan
    (255, 136, 0),    # Vegas Amber
    (170, 75, 255),   # Ultraviolet
    (0, 255, 160),    # Acid Teal
]

# Two Iconic Blade Runner 2049 Atmospheres (Toggle with 'W')
ATMOSPHERES = {
    "night": {
        "sky_top": (8, 12, 24),
        "sky_bottom": (22, 34, 58),
        "sun_core": (255, 180, 90),
        "sun_glow": (210, 95, 45),
        "building_dark": (15, 20, 32),
        "building_mid": (22, 28, 42),
        "rib_color": (42, 54, 74),
        "rain_color": (110, 175, 210),
        "beam_color": (255, 235, 160, 48),
    },
    "smog": {
        "sky_top": (125, 48, 18),
        "sky_bottom": (225, 118, 42),
        "sun_core": (255, 225, 150),
        "sun_glow": (255, 155, 65),
        "building_dark": (48, 22, 14),
        "building_mid": (66, 30, 18),
        "rib_color": (98, 48, 26),
        "rain_color": (245, 185, 120),
        "beam_color": (255, 240, 190, 55),
    },
}

# Rain drops (x, y, length, speed)
def create_rain(count=95):
    return [
        [random.uniform(0, WIDTH), random.uniform(0, HEIGHT), random.randint(14, 28), random.uniform(360, 560)]
        for _ in range(count)
    ]

def get_initial_state():
    return {
        "paused": False,
        "atmosphere": "night",  # 'night' (Rainy LA) or 'smog' (Orange Dust)
        "pulse_phase": 0.0,     # Scaling animation
        "beam_phase": 0.0,      # Rotation animation
        "spinner1_x": 150.0,    # Translation animation (Right)
        "spinner2_x": 850.0,    # Translation animation (Left)
        "player_x": 400.0,      # Player Police Spinner X
        "player_y": 605.0,      # Player Police Spinner Y
        "dragging": False,
        "drag_offset": (0, 0),
        "building_colors": [0, 1, 2, 1, 0],
        "rain": create_rain(),
    }

state = get_initial_state()

# Clickable building regions for Mouse Interaction
BUILDING_RECTS = [
    pygame.Rect(40, 330, 200, 410),   # Left Megastructure + Holo Billboard
    pygame.Rect(265, 375, 155, 365),  # Mid-Left Stepped Tower
    pygame.Rect(440, 220, 320, 520),  # Center Wallace-style Ziggurat
    pygame.Rect(790, 330, 145, 410),  # Mid-Right Monolith
    pygame.Rect(970, 420, 180, 320),  # Right Industrial Tower
]

# Pre-create transparent overlay for volumetric searchlights
beam_surface = pygame.Surface((WIDTH, HEIGHT), pygame.SRCALPHA)

# ==========================================
# Drawing Functions (4+ 2D Shapes)
# ==========================================
def draw_sky_gradient(atmo):
    top = atmo["sky_top"]
    bot = atmo["sky_bottom"]
    steps = 40
    band_h = HEIGHT // steps
    for i in range(steps):
        t = i / (steps - 1)
        col = (
            int(top[0] + (bot[0] - top[0]) * t),
            int(top[1] + (bot[1] - top[1]) * t),
            int(top[2] + (bot[2] - top[2]) * t),
        )
        pygame.draw.rect(screen, col, (0, i * band_h, WIDTH, band_h + 1))

def draw_hazy_sun(atmo, phase):
    # CIRCLES + SCALING Animation
    pulse = int(78 + 11 * math.sin(phase))
    pygame.draw.circle(screen, atmo["sun_glow"], (1010, 155), pulse, 3)
    pygame.draw.circle(screen, atmo["sun_core"], (1010, 155), 56)

def draw_searchlights(atmo, beam_phase):
    # TRIANGLES + ROTATION Animation (Sweeping beams from Ziggurat top)
    beam_surface.fill((0, 0, 0, 0))
    origin = (600, 205)
    length = 680

    # Left & right sweeping angles
    angles = [
        -math.pi / 2 - 0.55 + 0.42 * math.sin(beam_phase),
        -math.pi / 2 + 0.55 - 0.42 * math.cos(beam_phase * 0.85),
    ]
    spread = 0.085
    for ang in angles:
        p1 = (origin[0] + length * math.cos(ang - spread), origin[1] + length * math.sin(ang - spread))
        p2 = (origin[0] + length * math.cos(ang + spread), origin[1] + length * math.sin(ang + spread))
        pygame.draw.polygon(beam_surface, atmo["beam_color"], [origin, p1, p2])

    screen.blit(beam_surface, (0, 0))

def draw_megastructures(atmo, color_indices, pulse_phase):
    dark = atmo["building_dark"]
    mid = atmo["building_mid"]
    rib = atmo["rib_color"]

    # Ground & Horizon Line
    pygame.draw.rect(screen, dark, (0, 740, WIDTH, 60))
    pygame.draw.line(screen, NEON_PALETTE[color_indices[2]], (0, 740), (WIDTH, 740), 3)

    # 1. Left Brutalist Megastructure + Pulsing Hologram Billboard
    c0 = NEON_PALETTE[color_indices[0]]
    pts0 = [(40, 740), (65, 330), (215, 330), (240, 740)]
    pygame.draw.polygon(screen, mid, pts0)
    pygame.draw.polygon(screen, rib, pts0, 2)
    pygame.draw.rect(screen, dark, (85, 380, 110, 145))
    pygame.draw.rect(screen, c0, (85, 380, 110, 145), 3)
    holo_r = int(24 + 5 * math.sin(pulse_phase * 1.4))
    pygame.draw.circle(screen, c0, (140, 440), holo_r, 2)
    pygame.draw.line(screen, c0, (105, 495), (175, 495), 3)

    # 2. Mid-Left Stepped Tower
    c1 = NEON_PALETTE[color_indices[1]]
    pts1 = [(265, 740), (265, 430), (305, 430), (305, 375),
            (395, 375), (395, 430), (420, 430), (420, 740)]
    pygame.draw.polygon(screen, dark, pts1)
    pygame.draw.polygon(screen, rib, pts1, 2)
    for wy in (470, 515, 560, 605):
        pygame.draw.line(screen, c1, (295, wy), (390, wy), 3)

    # 3. Center Iconic Ziggurat / Pyramid Tower (Wallace Corp Inspired)
    c2 = NEON_PALETTE[color_indices[2]]
    ziggurat = [(440, 740), (520, 220), (680, 220), (760, 740)]
    pygame.draw.polygon(screen, mid, ziggurat)
    pygame.draw.polygon(screen, c2, ziggurat, 2)
    pygame.draw.rect(screen, dark, (545, 195, 110, 25))
    pygame.draw.rect(screen, c2, (545, 195, 110, 25), 2)
    # Architectural Ribs (Lines)
    pygame.draw.line(screen, rib, (555, 220), (515, 740), 2)
    pygame.draw.line(screen, rib, (600, 220), (600, 740), 2)
    pygame.draw.line(screen, rib, (645, 220), (685, 740), 2)
    # Pulsing Hologram Ring (Scaling Circle)
    ring_r = int(42 + 8 * math.sin(pulse_phase))
    pygame.draw.circle(screen, c2, (600, 430), ring_r, 3)

    # 4. Mid-Right Slanted Monolith + Triangular Holo Emblem
    c3 = NEON_PALETTE[color_indices[3]]
    pts3 = [(790, 740), (790, 380), (935, 330), (935, 740)]
    pygame.draw.polygon(screen, dark, pts3)
    pygame.draw.polygon(screen, rib, pts3, 2)
    pygame.draw.rect(screen, mid, (820, 425, 85, 110))
    pygame.draw.rect(screen, c3, (820, 425, 85, 110), 2)
    pygame.draw.polygon(screen, c3, [(862, 445), (835, 510), (890, 510)], 2)

    # 5. Right Industrial Tower + Twin Spires (Triangles)
    c4 = NEON_PALETTE[color_indices[4]]
    pygame.draw.rect(screen, mid, (970, 420, 180, 320))
    pygame.draw.rect(screen, rib, (970, 420, 180, 320), 2)
    pygame.draw.polygon(screen, dark, [(995, 420), (1020, 340), (1045, 420)])
    pygame.draw.polygon(screen, c4, [(995, 420), (1020, 340), (1045, 420)], 2)
    pygame.draw.polygon(screen, dark, [(1075, 420), (1100, 340), (1125, 420)])
    pygame.draw.polygon(screen, c4, [(1075, 420), (1100, 340), (1125, 420)], 2)
    for wy in (480, 535, 590):
        pygame.draw.line(screen, c4, (1000, wy), (1120, wy), 2)

def draw_spinner(x, y, accent_color, facing_right=True):
    # Flying Spinner (Polygon + Circular Thrusters)
    if facing_right:
        body = [(x, y + 25), (x + 25, y + 8), (x + 95, y + 12),
                (x + 120, y + 25), (x + 100, y + 38), (x + 15, y + 38)]
    else:
        body = [(x, y + 25), (x + 25, y + 12), (x + 95, y + 8),
                (x + 120, y + 25), (x + 105, y + 38), (x + 20, y + 38)]
    pygame.draw.polygon(screen, (20, 26, 38), body)
    pygame.draw.polygon(screen, accent_color, body, 2)
    pygame.draw.circle(screen, accent_color, (int(x + 28), int(y + 38)), 7)
    pygame.draw.circle(screen, accent_color, (int(x + 92), int(y + 38)), 7)

def draw_player_spinner(x, y):
    # Downward Scanner Beam (Triangle)
    beam = [(x, y + 16), (x - 32, y + 82), (x + 32, y + 82)]
    pygame.draw.polygon(screen, (255, 220, 110), beam, 2)
    # Tail Fin (Triangle)
    fin = [(x - 52, y), (x - 72, y - 10), (x - 44, y - 10)]
    pygame.draw.polygon(screen, (0, 229, 255), fin)
    # Main Hull (Polygon)
    hull = [(x - 58, y), (x - 30, y - 18), (x + 32, y - 18),
            (x + 62, y), (x + 44, y + 16), (x - 42, y + 16)]
    pygame.draw.polygon(screen, (18, 28, 42), hull)
    pygame.draw.polygon(screen, (0, 229, 255), hull, 3)
    # Thrusters (Circles)
    pygame.draw.circle(screen, (255, 120, 30), (int(x - 28), int(y + 16)), 8)
    pygame.draw.circle(screen, (255, 120, 30), (int(x + 30), int(y + 16)), 8)

def draw_rain(atmo, drops):
    # LINES + TRANSLATION Animation
    col = atmo["rain_color"]
    for dx, dy, length, _ in drops:
        pygame.draw.line(screen, col, (dx, dy), (dx - 4, dy + length), 1)

# ==========================================
# Main Loop
# ==========================================
running = True
while running:
    dt = clock.tick(60) / 1000.0

    for event in pygame.event.get():
        if event.type == pygame.QUIT:
            running = False

        # Keyboard Controls
        elif event.type == pygame.KEYDOWN:
            if event.key == pygame.K_SPACE:
                state["paused"] = not state["paused"]
            elif event.key == pygame.K_w:
                state["atmosphere"] = "smog" if state["atmosphere"] == "night" else "night"
            elif event.key == pygame.K_r:
                state = get_initial_state()
            elif event.key == pygame.K_ESCAPE:
                running = False

        # Mouse Controls (Drag Player Spinner or Click Building to Cycle Neon Color)
        elif event.type == pygame.MOUSEBUTTONDOWN and event.button == 1:
            mx, my = event.pos
            if math.hypot(mx - state["player_x"], my - state["player_y"]) < 65:
                state["dragging"] = True
                state["drag_offset"] = (state["player_x"] - mx, state["player_y"] - my)
            else:
                for i, rect in enumerate(BUILDING_RECTS):
                    if rect.collidepoint(mx, my):
                        state["building_colors"][i] = (state["building_colors"][i] + 1) % len(NEON_PALETTE)
                        break

        elif event.type == pygame.MOUSEBUTTONUP and event.button == 1:
            state["dragging"] = False

        elif event.type == pygame.MOUSEMOTION and state["dragging"]:
            mx, my = event.pos
            state["player_x"] = max(75, min(WIDTH - 75, mx + state["drag_offset"][0]))
            state["player_y"] = max(60, min(HEIGHT - 90, my + state["drag_offset"][1]))

    # Continuous Arrow-Key Piloting
    keys = pygame.key.get_pressed()
    speed = 290 * dt
    if keys[pygame.K_LEFT]:
        state["player_x"] = max(75, state["player_x"] - speed)
    if keys[pygame.K_RIGHT]:
        state["player_x"] = min(WIDTH - 75, state["player_x"] + speed)
    if keys[pygame.K_UP]:
        state["player_y"] = max(60, state["player_y"] - speed)
    if keys[pygame.K_DOWN]:
        state["player_y"] = min(HEIGHT - 90, state["player_y"] + speed)

    # Update Continuous Animations
    if not state["paused"]:
        state["pulse_phase"] += 2.4 * dt
        state["beam_phase"] += 1.2 * dt

        state["spinner1_x"] += 195 * dt
        if state["spinner1_x"] > WIDTH + 40:
            state["spinner1_x"] = -140

        state["spinner2_x"] -= 235 * dt
        if state["spinner2_x"] < -140:
            state["spinner2_x"] = WIDTH + 40

        for drop in state["rain"]:
            drop[0] -= 45 * dt
            drop[1] += drop[3] * dt
            if drop[1] > HEIGHT:
                drop[0] = random.uniform(0, WIDTH + 40)
                drop[1] = random.uniform(-40, -5)

    # Render Frame
    atmo = ATMOSPHERES[state["atmosphere"]]
    draw_sky_gradient(atmo)
    draw_hazy_sun(atmo, state["pulse_phase"])
    draw_searchlights(atmo, state["beam_phase"])
    draw_megastructures(atmo, state["building_colors"], state["pulse_phase"])
    draw_spinner(state["spinner1_x"], 215, (0, 229, 255), facing_right=True)
    draw_spinner(state["spinner2_x"], 275, (255, 42, 133), facing_right=False)
    draw_player_spinner(state["player_x"], state["player_y"])
    draw_rain(atmo, state["rain"])

    pygame.display.flip()

pygame.quit()
sys.exit()