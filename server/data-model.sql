


create table inventory_count (
	id int not null primary key,
	sbt_qty int not null,
	qty int not null,
	code text not null,
	descrip text not null,
	cost numeric(10,2)
);

create table inventory_log (
	item_id int not null,
	device text not null,
	counted int not null,
	occured timestamp not null default now()
);

