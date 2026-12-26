"""Pocket Lab. Usage: python lab.py PORT bode   or   python lab.py PORT diode NAME"""
import sys, time
import numpy as np
import matplotlib.pyplot as plt
import serial

VREF = 5.0            # measure your 5V pin and put the real value here
R_FILTER, C_FILTER = 10e3, 100e-9
R_SENSE = 1000.0

def ask(port, command, tries=4):
    expected = 1 if command.startswith("B") else 141
    for attempt in range(1, tries + 1):
        port.reset_input_buffer()
        port.write((command + "\n").encode())
        rows = []
        while True:
            line = port.readline().decode(errors="ignore").strip()
            if not line or line == "END":
                break
            parts = line.split(",")
            if len(parts) == 2:
                rows.append(parts)
        if line == "END" and len(rows) == expected and len({len(r) for r in rows}) == 1:
            return np.array(rows, dtype=float)
        print(f"  retry {attempt}: got {len(rows)} of {expected} rows")
        time.sleep(2)
    raise RuntimeError("Still no good reply. Unplug the R4, plug it back in and rerun.")

def bode(port):
    freqs = np.logspace(1, np.log10(2000), 25)
    H = []
    for f in freqs:
        d = ask(port, f"B {f:.3f}")
        H.append(d[0, 0] + 1j * d[0, 1])
        print(f"{f:8.1f} Hz  gain {20*np.log10(abs(H[-1])):6.2f} dB")
    H = np.array(H)
    theory = 1 / (1 + 2j * np.pi * freqs * R_FILTER * C_FILTER)
    fig, (a1, a2) = plt.subplots(2, 1, sharex=True)
    a1.semilogx(freqs, 20*np.log10(abs(H)), "o", label="measured")
    a1.semilogx(freqs, 20*np.log10(abs(theory)), label="theory")
    a2.semilogx(freqs, np.degrees(np.angle(H)), "o")
    a2.semilogx(freqs, np.degrees(np.angle(theory)))
    a1.set_ylabel("Gain (dB)"); a2.set_ylabel("Phase (deg)"); a2.set_xlabel("Frequency (Hz)")
    a1.legend()
    np.savetxt("bode.csv", np.column_stack([freqs, H.real, H.imag]), delimiter=",",
               header="freq_hz,real,imag")
    plt.savefig("bode.png", dpi=200)

def diode(port, name):
    d = ask(port, "D") * VREF / 16383
    v = d[:, 1]
    i = (d[:, 0] - d[:, 1]) / R_SENSE * 1000
    np.savetxt(f"{name}.csv", np.column_stack([v, i]), delimiter=",", header="volts,milliamps")
    plt.plot(v, i, ".-")
    plt.xlabel("Diode voltage (V)"); plt.ylabel("Current (mA)"); plt.title(name); plt.grid(True)
    plt.savefig(f"{name}.png", dpi=200)

if __name__ == "__main__":
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    with serial.Serial(sys.argv[1], 115200, timeout=10) as port:
        time.sleep(2)
        if sys.argv[2] == "bode":
            bode(port)
        else:
            diode(port, sys.argv[3] if len(sys.argv) > 3 else "diode")
    plt.show()
