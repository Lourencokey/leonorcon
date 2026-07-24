Name:           leonorcon
Version:        1.1.0
Release:        1%{?dist}
Summary:        Nintendo Switch Joy-Con Pairing Tool
License:        MIT
Source0:        {{{ git_dir_pack }}}
%global debug_package %{nil}

BuildRequires:  gcc-c++
BuildRequires:  gtkmm4.0-devel
BuildRequires:  libadwaita-devel

Requires:       gtkmm4.0
Requires:       libadwaita
Requires:       expect
Requires:       bluez

%description
Quick Joy-Con Re-pairing Tool for Linux.

%prep
{{{ git_dir_setup_macro }}}

%build
g++ leonorcon-gui.cpp -o leonorcon-gui `pkg-config --cflags --libs gtkmm-4.0 libadwaita-1`

%install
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
/opt/leonorcon/
/usr/bin/leonorcon
/usr/share/applications/moe.lourencokey.leonorcon.desktop
/usr/share/icons/hicolor/scalable/apps/moe.lourencokey.leonorcon.png

%changelog
* Fri Jul 24 2026 Lourencokey <lourencocruzm@gmail.com> - 1.1.0-1
- Added dynamic multi-device support (Pro Controller, generic Nintendo devices, some "knock off" Joy-Cons)
- Improved general UI and logs

* Thu Jul 23 2026 Lourencokey <lourencocruzm@gmail.com> - 1.0.0-1
- Initial release
