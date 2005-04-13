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


class Server

    def initialize
	@saved_items=Hash.new
	res = NAS::DB.instance.exec( 'select id,code,descrip,sbt_qty,qty,cost from inventory_count' )
	res.result.each do | row |
	    @saved_items[ row[0].to_i ] = Item.new( row )
	end

	gs = TCPserver.open('192.168.0.1', 1111)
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
	    puts "Rescued #{reason}"
	    text=reason
	    
	end

    end


    def get_item( id )
	@saved_items[ id ]
    end

end




Server.new



