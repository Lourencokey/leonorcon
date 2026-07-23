Name:           leonorcon
Version:        1.0.0
Release:        1%{?dist}
Summary:        Nintendo Switch Joy-Con Pairing Tool
License:        MIT
Source0:        %{name}-%{version}.tar.gz

# Dependencies needed by Copr to compile your code
BuildRequires:  gcc-c++
BuildRequires:  gtkmm4.0-devel
BuildRequires:  libadwaita-devel

# Dependencies needed by the user's system to run your app
Requires:       gtkmm4.0
Requires:       libadwaita
Requires:       expect
Requires:       bluez

%description
Quick Joy-Con Re-pairing Tool for Linux.

%prep
# Copr handles the source tarball extraction
%autosetup -n %{name}-%{version} -c

%build
# Compile the application!
g++ leonorcon-gui.cpp -o leonorcon-gui `pkg-config --cflags --libs gtkmm-4.0 libadwaita-1`

%install
# Recreate the exact buildroot structure we used earlier
mkdir -p %{buildroot}/opt/leonorcon
mkdir -p %{buildroot}/usr/bin
mkdir -p %{buildroot}/usr/share/applications
mkdir -p %{buildroot}/usr/share/icons/hicolor/scalable/apps/

cp leonorcon-gui %{buildroot}/opt/leonorcon/
cp leonorcon.sh %{buildroot}/opt/leonorcon/
cp leonorcon.png %{buildroot}/opt/leonorcon/
cp Adwaita_input-gaming-symbolic.svg %{buildroot}/opt/leonorcon/

chmod +x %{buildroot}/opt/leonorcon/leonorcon-gui
chmod +x %{buildroot}/opt/leonorcon/leonorcon.sh

ln -s /opt/leonorcon/leonorcon-gui %{buildroot}/usr/bin/leonorcon

cp leonorcon.desktop %{buildroot}/usr/share/applications/moe.lourencokey.leonorcon.desktop
cp leonorcon.png %{buildroot}/usr/share/icons/hicolor/scalable/apps/moe.lourencokey.leonorcon.png

%files
/opt/leonorcon/leonorcon-gui
/opt/leonorcon/leonorcon.sh
/opt/leonorcon/leonorcon.png
/opt/leonorcon/Adwaita_input-gaming-symbolic.svg
/usr/bin/leonorcon
/usr/share/applications/moe.lourencokey.leonorcon.desktop
/usr/share/icons/hicolor/scalable/apps/moe.lourencokey.leonorcon.png