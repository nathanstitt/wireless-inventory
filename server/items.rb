require 'singleton'
require 'thread'
require 'nas/money/Money'
require 'postgres'
require 'nas/local_config'
require 'nas/db'
class Items

    include Singleton
    

    def initialize
	@items=Array.new
	res = NAS::DB.instance.exec( 'select id,code,descrip,sbt_qty,qty,cost from inventory_count' )
	res.result.each do | row |
	    @items[ row[0].to_i ] = Item.new( row )
	end
    end


    def []( index )
	@items[ index ]
    end



end
