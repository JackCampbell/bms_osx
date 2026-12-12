void hk_Local_Constraint_System::get_effected_entities(hk_Array<hk_Entity*>& ent_out)
{
	for (hk_Array<hk_Entity*>::iterator i = m_bodies.start();
		m_bodies.is_valid(i);
		i = m_bodies.next(i))
	{
		ent_out.add_element(m_bodies.get_element(i));
	}
}
