# Leonorcon

<img src="leonorcon.png" alt="Leonorcon Icon" width="150">

**Leonorcon** is a Quick Joy-Con Re-pairing Tool for Linux. 

If you frequently switch your Joy-Cons between your Nintendo Switch and your computer, this application allows you to quickly re-pair them to your PC without navigating through your system's Bluetooth menus or manually deleting old profiles.

---

## Features

* **Automated Re-pairing:** Removes previous Bluetooth profiles, then automatically trusts and connects both Joy-Cons simultaneously.
* **LED Status Sync:** Updates the interface to match the physical LED player patterns assigned to your controllers upon connection.
* **GTK4 / libadwaita UI:** Provides a straightforward graphical dashboard that runs the pairing script asynchronously, displaying real-time MAC addresses and connection statuses.

---

## Installation (Fedora / RPM)

You can easily install Leonorcon via its official [Copr repository](https://copr.fedorainfracloud.org/coprs/leonorlock/leonorcon/). 

Open your terminal and run the following commands:

```bash
dnf copr enable leonorlock/leonorcon
dnf install leonorcon
```

---

## Building from Source

If you are using a different Linux distribution, you can easily build Leonorcon from the source code.

### Prerequisites

Make sure your system has the following dependencies installed:

* `gcc-c++`
* `gtkmm4.0-devel`
* `libadwaita-devel`
* `expect`
* `bluez`

**Note:** The package names listed below are for Fedora/RHEL-based systems. If you are using another distribution (like Debian, Ubuntu, or Arch Linux), these dependencies will likely have different names in your package manager (for example, `libgtkmm-4.0-dev` instead of `gtkmm4.0-devel`).

### Compilation

1. Clone the repository and navigate into the folder.
2. Compile the graphical interface using `g++`:
   ```bash
   g++ -Wall -std=c++17 -o leonorcon-gui leonorcon-gui.cpp $(pkg-config --cflags --libs gtk4 gtkmm-4.0 libadwaita-1)
   ```
3. Run the compiled executable. (Ensure `leonorcon.sh`, `leonorcon.png`, and `Adwaita_input-gaming-symbolic.svg` are in the same directory).

---

## How to Use

1. **Initial Setup**: Ensure your Joy-Cons have been paired with your computer manually at least once using your system's standard Bluetooth settings. 
2. **Quick Re-pairing**: Open Leonorcon.
3. Press and hold the **SYNC** buttons on both Joy-Cons until the green LED lights begin bouncing back and forth.
4. Click **Pair Controllers** in the application. The tool will run the pairing script in the background to handle the rest.
5. When the application confirms a successful connection and the lights on your controllers become static, you can safely close the window.

---

## License

This project is licensed under the [MIT License](LICENSE)
