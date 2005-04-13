require 'nas/money/Money'


class Item
    attr_reader :db_id, :sbt_qty, :qty, :code, :cost, :descrip

    def initialize( row )
	#	    @mutex=Mutex.new
	( @db_id, @code, @descrip, @sbt_qty, @qty, @cost ) = row
	@db_id=@db_id.to_i
	@sbt_qty=@sbt_qty.to_i
	@qty=@qty.to_i
	@cost=Money.new( @cost )
    end
    
    def set_count( dev, qty )
	#	    @mutex.synchronize do
	NAS::DB.instance.exec( "insert into inventory_log ( item_id, device, counted ) values ( #{db_id}, '#{dev}', #{qty})" )
	NAS::DB.instance.exec( "update inventory_count set qty=#{qty} where id=#{db_id}" )
	@qty=qty
	#	    end
    end
    
end
