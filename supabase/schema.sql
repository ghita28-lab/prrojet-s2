create table if not exists reservations (
  id bigserial primary key,
  customer_name text not null,
  resource_name text not null,
  start_time text not null,
  status text not null default 'confirmed',
  cancelled_at timestamptz
);
