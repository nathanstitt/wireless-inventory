#!/usr/bin/perl

#
# This example shows how to copy a table to a new one. Note the new
# and drop that will ensure delete on previous copy. Then you use
# create as the method of the old table, so that you do not need to
# specify the fields. Then get_record and set_record in the new
# table in the while loop, skipping (next) those with _DELETED flag
# set.
#

use strict;
use XBase;
use Palm::Memo;
use DBI qw(:sql_types);
use DBD::Pg qw(:pg_types);

my $dbh = DBI->connect("dbi:Pg:dbname=allmed", "allmed", "", {AutoCommit => 1});
$dbh->do("delete from inventory_count");
my $sth = $dbh->prepare("insert into inventory_count( id, sbt_qty, qty, code, um, descrip, cost ) values (  ?, ?, ?, ?, ?, ?, ? )");

my $dir = ".";
my $MAX_NUMBER_WORDS=255; #65535;
my $table = new XBase("$dir/arinvt.dbf") or die XBase->errstr();
my @items=();
my @ums=();


my $fat = new Palm::Memo;
$fat->{"creator"}="ALLM";
$fat->{"name"}="InventoryDB";

my $skinny = new Palm::Memo;
$skinny->{"creator"}="ALLM";
$skinny->{"name"}="InventoryDB";

open ( FILE,  ">$dir/dump.csv" );

my $id=0;
my @items=();
for my $recno ( 0 .. $table->last_record()) {
    my %rec = $table->get_record_as_hash($recno) or die $table->errstr();
    next if ( $rec{'ITEM'} !~ /\w/ || $rec{'COST'} !~ /\d/ || $rec{'ITEM'} =~ /^\_|^MISC/ );
    # exclude SS/X'ed items that we haven't sold since 2001
    if ( $rec{'ISBN'}=~m/X/ && $rec{'ONHAND'} == 0 && $rec{'SEQ'}!~/S/ && $rec{'SEQ'}!~/SS/ ) {
       $rec{'ISBN'}=~m#\d+/\d+/(\d\d)#;
        if ( $1 && ( ( $1 <= 99 && $1 > 20 ) || $1 <= 1 ) )  {
            next;
        }
    }
    $rec{'ONHAND'}=0 if ! $rec{'ONHAND'};
    $rec{'ITEM'} =~ s/^\s+//;
    push( @items, { 'item'=>uc($rec{'ITEM'}) , 'descrip'=> $rec{'DESCRIP2'} , 'um'=>$rec{'UNITMEASRE'}, 'qty'=> $rec{'ONHAND'},'cost'=>$rec{'COST'} } );
}

foreach my $rec (  sort { $a->{'item'} cmp $b->{'item'} } @items ) {
    $sth->execute( $id++,  $rec->{'qty'}, 0, $rec->{'item'}, $rec->{'um'}, $rec->{'descrip'}, $rec->{'cost'} );
    my $record = $skinny->append_Record;
    $record->{'data'}= pack( 'n',0 ) . $rec->{'item'} . pack( 'C',0 ) .  $rec->{'um'};

    $record = $fat->append_Record;
    $record->{'data'}=pack( 'n',0 ). $rec->{'item'} . pack( 'C',0 ) . $rec->{'um'} . pack( 'C',0 ) . $rec->{'descrip'};

   print FILE $rec->{'item'} . '|' . $rec->{'um'} . '|' . $rec->{'descrip'} . "\n";
}


$skinny->Write( "skinny.pdb" );
$fat->Write( "fat.pdb" );

