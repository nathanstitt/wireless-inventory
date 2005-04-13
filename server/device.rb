
require 'fcntl'

class WirelessDevice
    @@devices = Hash.new

    attr_reader :name

    def initialize( server, socket,name )
	@server=server
	@socket = socket
	@name=name
	puts "#{name} is accepted"
	blocking_read
    end

    def to_s
	@name
    end

    def blocking_read
	@reading=true 
	f = @socket.fcntl(Fcntl::F_GETFL)
	f |= File::NONBLOCK
	@socket.fcntl(Fcntl::F_SETFL, f)
	begin
	    while val = @socket.sysread(4)
		id = val.unpack( 'n' ).first
		item=@server.get_item( id )
		if ! item
		    puts  "Grave Error!, was passed id #{id} by device #{name}, however I have no record of it!"
		    @socket.close if ! @socket.closed?
		    break;
		end
		if val.size == 2  # only was sent an id, therfore we respond with qty & desc
		    type='query'
		    qty = item.qty
		    @socket.write( [ item.qty ].pack('n') + item.descrip + [ 0 ].pack('n') )
		else # was sent an id and qty, so record it
		    type='update'
		    ( id,qty) = val.unpack( "nn" )
		    item.set_qty( @name, qty )
		end
		printf( "%-15s %10s %8i %5i  %15s  %-60s\n", name, type, id, qty, item.code, item.descrip )
	    end
	    print( "#{name} is gone\n" )
	rescue Errno::ECONNRESET=>e
	    puts "#{@name} disconnected -> reset";
	rescue EOFError=>e
	    puts "#{@name} disconnected -> normal";
	ensure
	    @socket.close if ! @socket.closed?
	end
    end

    def reset( server, socket )
	@server=server
	if ! @socket.closed?
	    @socket.close
	end
	@socket=socket
	blocking_read
    end

    def WirelessDevice.get( server, socket )
	name=socket.gets.chomp
	if @@devices.has_key? name
	    puts "Exising device #{name}"
	    dev = @@devices[ name ]
	    dev.reset( server, socket )
	else
	    puts "New device #{name}"
	    dev=WirelessDevice.new( server, socket,name )
	    @@devices[ name ] = dev
	end
	return dev
    end


end
