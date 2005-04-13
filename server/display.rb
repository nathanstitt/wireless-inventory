require 'gtk2'
require 'socket'
require 'server/device'
require 'server/items'


class InventoryDisplay < Gtk::Window

    def initialize
	super(Gtk::Window::TOPLEVEL)

	signal_connect('key_press_event') do|widget,key|
	    Gtk.main_quit if key.keyval == 113
	end

      set_title('Sales Orders Awaiting Print')


	set_default_size(800, 600)

	txt=Gtk::Label.new('FooFlie')
	add(txt)

    end


    def run
	self.show_all
	while true
	    Gtk.main_iteration if Gtk.events_pending?
	end
    end

end
