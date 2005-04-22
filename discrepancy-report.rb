#!/usr/bin/ruby

require 'postgres'


pg = PGconn.connect( '192.168.1.6', -1, nil, nil, 'allmed', 'intranet','' )


# adjust to fit
pg.exec( "select * from inventory_count where qty > 0" ).result.each_hash {  | r |


}
