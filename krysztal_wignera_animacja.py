import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation

r = [] # polozenia cząstek

# Bezpieczne wczytywanie danych
with open("wigner_crystal_data.txt", "r") as file:
    for line in file:
        line = line.strip() # usuwamy białe znaki/nowe linie
        if not line:
            continue
        
        quantities = line.split('\t')
      
        quantities = [q for q in quantities if q] 
        
        t = [] 
        for i in range(0, len(quantities), 2):
            if i + 1 < len(quantities): 
                t.append((float(quantities[i]), float(quantities[i+1])))
        r.append(t)


if not r:
    print("Błąd: Brak danych do animacji. Sprawdź plik .txt!")
    exit()

fig = plt.figure() 
axis = plt.axes(xlim=(-10, 10), ylim=(-10, 10)) 

# Inicjalizacja punktów 
line, = axis.plot([], [], marker='o', linestyle='none', color='blue', markersize=5)

def init(): 
    line.set_data([], [])
    return line,
 
def animate(i):
    x = [particle[0] for particle in r[i]]
    y = [particle[1] for particle in r[i]]

    line.set_data(x, y)
    return line,
 

anim = FuncAnimation(fig, animate, init_func=init,
                     frames=len(r), interval=20, blit=True)

print(f"Generowanie animacji ({len(r)} klatek)...")

anim.save('krysztal_wignera.gif', writer='pillow', fps=30)
print("Gotowe! Zapisano jako krysztal_wignera.gif")


# anim.save('krysztal_wignera.mp4', writer='ffmpeg', fps=30)