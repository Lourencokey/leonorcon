#include <gtkmm.h>
#include <adwaita.h>
#include <iostream>
#include <string>
#include <array>
#include <filesystem>
#include <algorithm>
#include <vector>
#include <map>
#include <sys/wait.h>
#include <fcntl.h>
#include <cctype>

class ControllerCard : public Gtk::Box {
public:
    Gtk::Label title_label;
    Gtk::Label info_label;
    Gtk::Label status_label;
    Gtk::Image icon;
    Gtk::Box leds[4];
    Gtk::Box led_container{Gtk::Orientation::HORIZONTAL};

    ControllerCard(const std::string& name, const std::string& mac)
        : Gtk::Box(Gtk::Orientation::VERTICAL) {
        
        set_size_request(180, -1);
        set_spacing(6);
        set_halign(Gtk::Align::CENTER);
        set_valign(Gtk::Align::CENTER);
        
        set_margin_top(16);
        set_margin_bottom(16);
        set_margin_start(16);
        set_margin_end(16);

        title_label.set_text(name);
        title_label.add_css_class("title-label");

        info_label.set_text("MAC: " + mac);
        info_label.add_css_class("dim-label");
        info_label.add_css_class("info-label");

        status_label.set_text("Status: Connecting...");
        status_label.add_css_class("dim-label");

        icon.set_from_icon_name("Adwaita_input-gaming-symbolic");
        icon.set_pixel_size(48);
        icon.add_css_class("dim-label");

        led_container.set_halign(Gtk::Align::CENTER);
        for (int i = 0; i < 4; i++) {
            leds[i].add_css_class("led-box");
            leds[i].add_css_class("led-off");
            led_container.append(leds[i]);
        }

        append(title_label);
        append(icon);
        append(led_container);
        append(info_label);
        append(status_label);
    }

    void set_player_leds(int player_num) {
        const bool patterns[8][4] = {
            {true,  false, false, false},
            {true,  true,  false, false},
            {true,  true,  true,  false},
            {true,  true,  true,  true},
            {true,  false, false, true},
            {true,  false, true,  false},
            {true,  false, true,  true},
            {false, true,  true,  false}
        };

        for (int i = 0; i < 4; i++) {
            leds[i].remove_css_class("led-on");
            leds[i].add_css_class("led-off");
            if (player_num >= 1 && player_num <= 8 && patterns[player_num - 1][i]) {
                leds[i].remove_css_class("led-off");
                leds[i].add_css_class("led-on");
            }
        }
    }

    void set_connected(int player_num) {
        set_player_leds(player_num);
        status_label.set_text("Status: Connected (Player " + std::to_string(player_num) + ")");
        icon.remove_css_class("dim-label");
    }
};

class leonorconApp : public Gtk::Window {
public:
    leonorconApp() : 
        m_vbox(Gtk::Orientation::VERTICAL),
        m_button_box(Gtk::Orientation::HORIZONTAL),
        m_child_pid(0),
        m_stdout_fd(0) {
        
        std::error_code ec;
        std::filesystem::path exe_path = std::filesystem::read_symlink("/proc/self/exe", ec);
        if (ec) {
            exe_path = std::filesystem::current_path() / "leonorcon-gui";
        }
        m_executable_dir = exe_path.parent_path();
        
        set_title("Leonorcon");
        set_default_size(650, 450);
        set_resizable(false);
        
        adw_style_manager_set_color_scheme(
            adw_style_manager_get_default(), 
            ADW_COLOR_SCHEME_PREFER_DARK
        );
        
        auto css_provider = Gtk::CssProvider::create();
        css_provider->load_from_data(
            ".title-label { font-size: 18px; font-weight: bold; margin-bottom: 8px; }"
            ".led-box { min-width: 14px; min-height: 14px; border-radius: 1px; margin: 0 3px; }"
            ".led-off { background-color: #333333; }"
            ".led-on { background-color: #8aff00; }"
            ".info-label { font-size: 12px; margin-top: 8px; }"
        );
        Gtk::StyleContext::add_provider_for_display(
            Gdk::Display::get_default(), 
            css_provider, 
            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
        );
        
        auto header = Gtk::make_managed<Gtk::HeaderBar>();
        header->set_show_title_buttons(true);
        header->add_css_class("flat");
        
        m_log_button.set_label("Logs");
        m_log_button.signal_clicked().connect(sigc::mem_fun(*this, &leonorconApp::on_log_clicked));
        header->pack_start(m_log_button);
        
        m_info_button.set_icon_name("help-about-symbolic");
        m_info_button.signal_clicked().connect(sigc::mem_fun(*this, &leonorconApp::on_info_clicked));
        header->pack_end(m_info_button);
        
        m_about_dialog.set_program_name("Leonorcon");
        m_about_dialog.set_version("1.1.0");
        m_about_dialog.set_comments("Quick Joy-Con Re-pairing Tool\nMade by Leonorlock");
        m_about_dialog.set_website("https://lourencokey.moe");
        m_about_dialog.set_website_label("https://lourencokey.moe");
        m_about_dialog.set_license_type(Gtk::License::MIT_X11);
        try {
            auto logo_path = (m_executable_dir / "leonorcon.png").string();
            auto logo_texture = Gdk::Texture::create_from_filename(logo_path);
            m_about_dialog.set_logo(logo_texture);
        } catch (const Glib::Error& e) {
        }
        m_about_dialog.set_transient_for(*this);
        m_about_dialog.set_hide_on_close(true);
        set_titlebar(*header);
        
        m_log_window.set_title("Pairing Logs");
        m_log_window.set_default_size(500, 350);
        m_log_window.set_hide_on_close(true);
        m_scrolled_window.set_hexpand(true);
        m_scrolled_window.set_vexpand(true);
        m_output_view.set_editable(false);
        m_output_view.set_cursor_visible(false);
        m_buffer = m_output_view.get_buffer();
        m_scrolled_window.set_child(m_output_view);
        m_log_window.set_child(m_scrolled_window);
        
        m_vbox.set_spacing(16);
        m_vbox.set_margin_top(16);
        m_vbox.set_margin_bottom(16);
        m_vbox.set_margin_start(24);
        m_vbox.set_margin_end(24);
        set_child(m_vbox);
        
        m_label.set_markup("<span size='large' weight='bold'>Ready to connect.</span>\n\n<span alpha='70%'>Press and hold the SYNC buttons on all controllers\nuntil the green lights start bouncing back and forth.</span>");
        m_label.set_justify(Gtk::Justification::CENTER);
        m_vbox.append(m_label);
        
        m_pair_button.add_css_class("suggested-action");
        m_pair_button.add_css_class("pill");
        m_pair_button.set_halign(Gtk::Align::CENTER);
        m_pair_button.signal_clicked().connect(sigc::mem_fun(*this, &leonorconApp::on_button_clicked));
        
        m_button_label.set_text("Pair Controllers");
        m_spinner.set_visible(false);
        m_button_box.set_spacing(6);
        m_button_box.append(m_spinner);
        m_button_box.append(m_button_label);
        m_pair_button.set_child(m_button_box);
        m_vbox.append(m_pair_button);
        
        m_controllers_list.set_valign(Gtk::Align::START);
        m_controllers_list.set_halign(Gtk::Align::CENTER);
        m_controllers_list.set_spacing(16);
        m_controllers_list.set_margin_top(20);
        m_vbox.append(m_controllers_list);
        
        auto shortcut_controller = Gtk::ShortcutController::create();
        shortcut_controller->set_scope(Gtk::ShortcutScope::GLOBAL);
        auto trigger = Gtk::ShortcutTrigger::parse_string("<Control>q");
        auto action = Gtk::CallbackAction::create(
            [this](Gtk::Widget&, const Glib::VariantBase&) -> bool {
                this->close();
                return true;
            }
        );
        auto shortcut = Gtk::Shortcut::create(trigger, action);
        shortcut_controller->add_shortcut(shortcut);
        this->add_controller(shortcut_controller);
        
        auto icon_theme = Gtk::IconTheme::get_for_display(Gdk::Display::get_default());
        icon_theme->add_search_path(m_executable_dir.string());
    }

private:
    Gtk::Box m_vbox, m_button_box;
    Gtk::Label m_label, m_button_label;
    Gtk::Spinner m_spinner;
    Gtk::TextView m_output_view;
    Gtk::ScrolledWindow m_scrolled_window;
    Gtk::Button m_pair_button, m_log_button, m_info_button;
    Gtk::Window m_log_window;
    Gtk::AboutDialog m_about_dialog;
    Glib::RefPtr<Gtk::TextBuffer> m_buffer;
    
    Gtk::Box m_controllers_list{Gtk::Orientation::VERTICAL};
    int m_controllers_count = 0;
    Gtk::Box* m_current_row = nullptr;
    std::map<std::string, ControllerCard*> m_cards;
    std::filesystem::path m_executable_dir;
    Glib::Pid m_child_pid;
    int m_stdout_fd;
    sigc::connection m_io_connection;
    sigc::connection m_child_watch;

    void on_info_clicked() {
        m_about_dialog.set_visible(true);
        m_about_dialog.present();
    }

    void clean_string(std::string& str) {
        str.erase(std::remove(str.begin(), str.end(), '\n'), str.end());
        str.erase(std::remove(str.begin(), str.end(), '\r'), str.end());
        
        size_t start_pos = 0;
        while ((start_pos = str.find("\x1b[")) != std::string::npos) {
            size_t end_pos = start_pos + 2;
            while (end_pos < str.length() && !isalpha(str[end_pos])) {
                end_pos++;
            }
            if (end_pos < str.length()) {
                str.erase(start_pos, end_pos - start_pos + 1);
            } else {
                str.erase(start_pos);
            }
        }
    }

    void clear_controllers() {
        m_cards.clear();
        while (auto child = m_controllers_list.get_first_child()) {
            m_controllers_list.remove(*child);
        }
        m_current_row = nullptr;
        m_controllers_count = 0;
    }

    void add_or_update_controller(const std::string& mac, const std::string& name, int player_num) {
        if (m_cards.find(mac) == m_cards.end()) {
            auto card = Gtk::make_managed<ControllerCard>(name, mac);
            m_cards[mac] = card;
            
            if (m_controllers_count % 2 == 0) {
                m_current_row = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL);
                m_current_row->set_valign(Gtk::Align::START);
                m_current_row->set_halign(Gtk::Align::CENTER);
                m_current_row->set_spacing(24);
                m_controllers_list.append(*m_current_row);
            }
            
            m_current_row->append(*card);
            m_controllers_count++;
        }
        if (player_num > 0) {
            m_cards[mac]->set_connected(player_num);
        }
    }

    void on_button_clicked() {
        m_pair_button.set_sensitive(false);
        m_button_label.set_text("Scanning and Pairing...");
        m_spinner.set_visible(true);
        m_spinner.start();
        m_buffer->set_text("");
        clear_controllers();
        run_pairing_script();
    }

    void on_log_clicked() {
        m_log_window.set_visible(true);
        m_log_window.present();
    }

    void append_output(const Glib::ustring& text) {
        m_buffer->insert(m_buffer->end(), text);
        auto mark = m_buffer->get_insert();
        m_output_view.scroll_to(mark, 0.0, 0.5, 0.5);
    }

    void run_pairing_script() {
        std::string script_path = (m_executable_dir / "leonorcon.sh").string();
        std::vector<std::string> argv = { "bash", "-c", "bash '" + script_path + "' 2>&1" };
        try {
            Glib::spawn_async_with_pipes(
                m_executable_dir.string(),
                argv,
                Glib::SpawnFlags::DO_NOT_REAP_CHILD | Glib::SpawnFlags::SEARCH_PATH,
                sigc::slot<void()>(),
                &m_child_pid,
                nullptr,
                &m_stdout_fd,
                nullptr
            );
            int flags = fcntl(m_stdout_fd, F_GETFL, 0);
            fcntl(m_stdout_fd, F_SETFL, flags | O_NONBLOCK);
            Glib::RefPtr<Glib::IOChannel> out_channel = Glib::IOChannel::create_from_fd(m_stdout_fd);
            out_channel->set_encoding("");
            m_io_connection = Glib::signal_io().connect(
                sigc::bind(sigc::mem_fun(*this, &leonorconApp::on_script_output), out_channel),
                m_stdout_fd,
                Glib::IOCondition::IO_IN | Glib::IOCondition::IO_HUP
            );
            m_child_watch = Glib::signal_child_watch().connect(
                sigc::mem_fun(*this, &leonorconApp::on_script_finished),
                m_child_pid
            );
        } catch (const Glib::SpawnError& e) {
            append_output(std::string("Failed to spawn script: ") + e.what() + "\n");
            on_failure();
        }
    }

    bool on_script_output(Glib::IOCondition condition, Glib::RefPtr<Glib::IOChannel> channel) {
        if ((condition & Glib::IOCondition::IO_IN) == Glib::IOCondition::IO_IN) {
            Glib::ustring line;
            Glib::IOStatus status;
            try {
                while ((status = channel->read_line(line)) == Glib::IOStatus::NORMAL) {
                    append_output(line);
                    process_output_line(line);
                }
            } catch (const Glib::Error& e) {
            }
        }
        if ((condition & Glib::IOCondition::IO_HUP) == Glib::IOCondition::IO_HUP) {
            return false;
        }
        return true;
    }

    void process_output_line(std::string line) {
        clean_string(line);
        std::string key_found = "DEVICE_FOUND|";
        std::string key_connected = "PLAYER_CONNECTED|";
        size_t pos;
        if ((pos = line.find(key_found)) != std::string::npos) {
            std::string data = line.substr(pos + key_found.length());
            size_t sep = data.find('|');
            if (sep != std::string::npos) {
                std::string mac = data.substr(0, sep);
                std::string name = data.substr(sep + 1);
                add_or_update_controller(mac, name, 0);
            }
        } else if ((pos = line.find(key_connected)) != std::string::npos) {
            std::string data = line.substr(pos + key_connected.length());
            size_t sep = data.find('|');
            if (sep != std::string::npos) {
                std::string mac = data.substr(0, sep);
                try {
                    int player_num = std::stoi(data.substr(sep + 1));
                    add_or_update_controller(mac, "", player_num);
                } catch (...) {}
            }
        }
    }

    void on_script_finished(Glib::Pid pid, int child_status) {
        Glib::spawn_close_pid(pid);
        m_child_pid = 0;
        if (m_io_connection.connected()) {
            m_io_connection.disconnect();
        }
        int return_code = -1;
        if (WIFEXITED(child_status)) {
            return_code = WEXITSTATUS(child_status);
        }
        if (return_code == 0) {
            on_success();
        } else if (return_code == 2) {
            on_first_time();
        } else {
            on_failure();
        }
    }

    void on_success() {
        m_spinner.stop();
        m_spinner.set_visible(false);
        m_label.set_markup("<span size='large' weight='bold' >Connected Successfully.</span>\n\n<span alpha='70%'>The lights on your Joy-Cons should now be static.\nYou can close this window.</span>");
        m_button_label.set_text("Connected");
        m_pair_button.remove_css_class("suggested-action");
    }

    void on_first_time() {
        m_spinner.stop();
        m_spinner.set_visible(false);
        m_label.set_markup("<span size='large' weight='bold'>First-Time Setup Required</span>\n\n<span alpha='70%'>Please pair your Joy-Cons manually once using your\nsystem's Bluetooth settings before using this tool.</span>");
        m_pair_button.set_sensitive(true);
        m_pair_button.add_css_class("suggested-action");
        m_button_label.set_text("Try Again");
    }

    void on_failure() {
        m_spinner.stop();
        m_spinner.set_visible(false);
        m_label.set_markup("<span size='large' weight='bold'>No controllers found.</span>\n\n<span alpha='70%'>Make sure your Joy-Cons are flashing and try again.</span>");
        m_pair_button.add_css_class("suggested-action");
        m_pair_button.set_sensitive(true);
        m_button_label.set_text("Try Again");
    }
};

int main(int argc, char *argv[]) {
    adw_init();
    auto app = Gtk::Application::create("moe.lourencokey.leonorcon");
    return app->make_window_and_run<leonorconApp>(argc, argv);
}