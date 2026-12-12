void IVP_Contact_Point::set_contact_normal( const IVP_U_Float_Point &normal )
{
	last_contact_normal_ws_x = normal.k[0];
	last_contact_normal_ws_y = normal.k[1];
	last_contact_point_ws.hesse_val = normal.k[2];
}
