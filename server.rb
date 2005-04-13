#!/usr/bin/ruby -Wall

require "gtk2"
require 'socket'
require 'server/device'
require 'server/item'
require 'thread'
require 'nas/money/Money'
require 'nas/widgets/get_string'
require 'postgres'
require 'nas/local_config'
require 'nas/db'

class InventoryServer < Gtk::Window

    COLUMN_ID, COLUMN_CODE, COLUMN_DESC, COLUMN_SQTY, COLUMN_QTY, COLUMN_COST, COLUMN_COST_CMP, COLUMN_DIF, COLUMN_DIF_CMP = *(0..8).to_a
    def initialize
	super()
	self.add(vbox=Gtk::VBox.new())
	hbox=Gtk::HBox.new
# 	vbox.pack_start( hbox )
# 	@pbar = Gtk::ProgressBar.new
# 	@pbar.set_orientation( 2 )
# 	hbox.pack_start( @pbar )
# 	hbox.pack_start( Gtk::Label.new("Foo Fie" ) )
	@saved_items=Hash.new

	sw = Gtk::ScrolledWindow.new(nil, nil)
	sw.shadow_type = Gtk::SHADOW_ETCHED_IN
	sw.set_policy(Gtk::POLICY_NEVER, Gtk::POLICY_AUTOMATIC)

	vbox.pack_start(sw, true, true, 0)

	model = Gtk::ListStore.new( Integer, String, String, Integer, Integer, String, Float, String, Float )

	@treeview = Gtk::TreeView.new(model)
	sw.add(@treeview)
	add_columns(@treeview)
	@treeview.rules_hint = true
	
	populate_model(model)

	set_default_size(800, 600)
    
	signal_connect('key_press_event') do|widget,key|
	    #Gtk::MessageDialog.new(self, Gtk::Dialog::MODAL, Gtk::MessageDialog::INFO, Gtk::MessageDialog::BUTTONS_OK, "test" ).run
	    Gtk.main_quit if key.keyval == 113
	    if key.keyval == 65470
		s=NAS::Widgets::GetString.new( 'Add Item', 'Item #' )
		itm=nil
		@saved_items.each{ | k,v | 
		    if v.code == s.to_s 
			itm=v
			break
		    end
		    }
		if itm
		    add_item(itm)
		else
		    report_error( "Item #{s.to_s} Not Found" )
		end
	    end 
	end

	show_all
	accept_connections
    end


    def get_iter( db_id )
	row = @treeview.model.iter_first
	ret=nil
 	if row
	    if row[ COLUMN_ID ] == db_id
		ret=row
	    else
		while row.next!
		    if row[ COLUMN_ID ] == db_id
			ret=row
			break
		    end
		end
	    end
 	end
	if ! ret
	    @saved_items.each{ | k,v | 
		if v.db_id == db_id
		    ret=add_item( v )
		    break
		end
	    }
	end
	return ret
    end

  def accept_connections
#    Items.instance # force potentially lengthy initialization to happen now
    @task_thread=Thread.new {
      
	   gs = TCPserver.open('192.168.1.127', 1111)
	   addr = gs.addr
	   addr.shift            # removes "AF_INET"
	   printf("server is on %s\n", addr.join(":"))

	   begin
	       while true
		   Thread.start( gs.accept ) do |s|
		      dev=WirelessDevice.get( self,s )
		   end
	       end
	   rescue RuntimeError => reason # Thrread is aborted for some reason
	       text=reason
		   
	   end

       }
   end

  def add_item( item )
      iter = @treeview.model.append
      iter[ COLUMN_ID   ] = item.db_id
      iter[ COLUMN_CODE ] = item.code
      iter[ COLUMN_DESC ] = item.descrip
      iter[ COLUMN_SQTY ] = item.sbt_qty
      iter[ COLUMN_QTY  ] = item.qty
      iter[ COLUMN_COST ] = item.cost.to_s
      iter[ COLUMN_COST_CMP ] = item.cost.to_f
      calc_iter( iter )
      return iter
  end

  def populate_model(model)
      res = NAS::DB.instance.exec( 'select id,code,descrip,sbt_qty,qty,cost from inventory_count' )
      res.result.each do | row |
	  cost = Money.new( row[5] )
	  sqty = row[ 3 ].to_i
	  qty  = row[ 4 ].to_i
	  id = row[0].to_i
	  if sqty > 0 || qty > 0
	      iter = model.append
	      iter[ COLUMN_ID   ] = id
	      iter[ COLUMN_CODE ] = row[1]
	      iter[ COLUMN_DESC ] = row[2]
	      iter[ COLUMN_SQTY ] = sqty
	      iter[ COLUMN_QTY  ] = qty
	      iter[ COLUMN_COST ] = cost.to_s
	      iter[ COLUMN_COST_CMP ] = cost.to_f
	      calc_iter( iter )
	  else
	      @saved_items[ id ] = Item.new( row )
	  end
      end
  end

  def calc_iter(iter)
      iter[ COLUMN_DIF  ] = ( Money.new( iter[ COLUMN_COST_CMP ] * iter[ COLUMN_SQTY ] ) - Money.new( iter[ COLUMN_COST_CMP ] * iter[ COLUMN_QTY ] ) ).to_s
      iter[ COLUMN_DIF_CMP ] = iter[ COLUMN_DIF  ].to_f
  end

  def qty_edited(cell, path_string, new_text, model)
      row = model.get_iter(Gtk::TreePath.new(path_string))
      set_qty( 'Console', row, new_text.to_i )
  end

  def set_qty( dev, iter, qty )
      iter[ COLUMN_QTY ] = qty
      calc_iter( iter )
      NAS::DB.instance.exec( "insert into inventory_log ( item_id, device, counted ) values ( #{iter[COLUMN_ID]}, '#{dev}', #{qty})" )
      NAS::DB.instance.exec( "update inventory_count set qty=#{qty} where id=#{iter[COLUMN_ID]}" )
  end

  def add_columns(treeview)
      # column for fixed toggles
      
      renderer = Gtk::CellRendererText.new
      column = Gtk::TreeViewColumn.new('CODE',
				       renderer,
				       'text' => COLUMN_CODE )

      column.set_sort_column_id( COLUMN_CODE )
      treeview.append_column( column )

      column = Gtk::TreeViewColumn.new('Description',
				       renderer,
				       'text' => COLUMN_DESC )
      column.set_sort_column_id( COLUMN_DESC )
      column.expand=true
      treeview.append_column( column )

      renderer = Gtk::CellRendererText.new
      renderer.xalign=0.5
      column = Gtk::TreeViewColumn.new('SBT Qty',
				       renderer,
				       'text' => COLUMN_SQTY )
      column.set_sort_column_id( COLUMN_SQTY )
      treeview.append_column( column )

      e_rend = Gtk::CellRendererText.new
      e_rend.editable=true
      e_rend.xalign=0.5
      column = Gtk::TreeViewColumn.new('Inv Qty',
				       e_rend,
				       'text' => COLUMN_QTY )
      column.set_sort_column_id( COLUMN_QTY )
      e_rend.signal_connect('edited') do |*args|
	  qty_edited( *args.push(treeview.model) )
      end
      treeview.append_column( column )

      renderer = Gtk::CellRendererText.new
      renderer.xalign=1
      column = Gtk::TreeViewColumn.new('Cost',
				       renderer,
				       'text' => COLUMN_COST )
      column.set_sort_column_id( COLUMN_COST_CMP )
      treeview.append_column( column )

      column = Gtk::TreeViewColumn.new('Difference',
				       renderer,
				       'text' => COLUMN_DIF )
      column.set_sort_column_id( COLUMN_DIF_CMP )
      treeview.append_column( column )



    end

   def quit
       self.destroy
       Gtk.main_quit
       true
   end

    def report_error( msg )
	dialog = Gtk::MessageDialog.new(
					nil,Gtk::Dialog::MODAL,Gtk::MessageDialog::ERROR,Gtk::MessageDialog::BUTTONS_CANCEL,msg
					)
	dialog.run
	dialog.destroy
    end



end

begin
    Thread.abort_on_exception=true # I found it very useful for debugging
    Gtk.init
    pb=InventoryServer.new
    Gtk.main
#rescue Exception=>e
#    $stderr.puts "Caught: #{e.class} #{e.to_s}"
end
