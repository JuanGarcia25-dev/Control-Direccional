import serial
import serial.tools.list_ports
import pygame
import sys
import time

# --- Buscar automáticamente el puerto del ESP32 ---
def find_esp32_port():
    ports = serial.tools.list_ports.comports()
    for port in ports:
        if "USB" in port.device or "COM" in port.device:
            print(f"✅ ESP32 encontrado en: {port.device}")
            return port.device
    print("❌ No se encontró automáticamente el ESP32.")
    sys.exit(1)

# Puedes dejarlo automático o forzarlo manualmente (por ejemplo "COM5")
port_name = find_esp32_port()

# --- Configurar conexión serial ---
try:
    ser = serial.Serial(port_name, 115200, timeout=0.1)
    time.sleep(2)
    print("🔌 Conexión Serial establecida correctamente.\n")
except Exception as e:
    print(f"Error al abrir el puerto serial: {e}")
    sys.exit(1)

# --- Inicializar juego ---
pygame.init()
WIDTH, HEIGHT = 400, 300
screen = pygame.display.set_mode((WIDTH, HEIGHT))
pygame.display.set_caption("🎮 Juego de Control Táctil con ESP32")
clock = pygame.time.Clock()

# --- Variables del personaje ---
player = pygame.Rect(WIDTH // 2 - 15, HEIGHT - 50, 30, 30)
velocity_y = 0
gravity = 1
jump_strength = -15
is_jumping = False
move_speed = 10

# --- Bucle principal ---
while True:
    for event in pygame.event.get():
        if event.type == pygame.QUIT:
            ser.close()
            pygame.quit()
            sys.exit()

    # --- Leer señal del ESP32 ---
    try:
        line = ser.readline().decode().strip()
        if line:
            print(f"📩 Señal recibida: {line}")

        # Movimiento según dirección táctil
        if line == "UP" and not is_jumping:
            velocity_y = jump_strength
            is_jumping = True
            print("⬆️ Salto detectado")

        elif line == "DOWN":
            player.y += move_speed
            print("⬇️ Bajando")

        elif line == "LEFT":
            player.x -= move_speed
            print("⬅️ Izquierda")

        elif line == "RIGHT":
            player.x += move_speed
            print("➡️ Derecha")

    except Exception as e:
        print(f"⚠️ Error leyendo serial: {e}")

    # --- Física del salto ---
    velocity_y += gravity
    player.y += velocity_y
    if player.y >= HEIGHT - 50:
        player.y = HEIGHT - 50
        velocity_y = 0
        is_jumping = False

    # --- Límites de pantalla ---
    if player.x < 0:
        player.x = 0
    elif player.x > WIDTH - player.width:
        player.x = WIDTH - player.width

    # --- Dibujar en pantalla ---
    screen.fill((20, 20, 20))
    pygame.draw.rect(screen, (0, 200, 255), player)
    pygame.display.flip()
    clock.tick(60)
