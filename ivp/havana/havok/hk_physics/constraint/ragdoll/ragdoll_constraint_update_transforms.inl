void hk_Ragdoll_Constraint::update_transforms(const hk_Transform& os_ks_0, const hk_Transform& os_ks_1)
{
	m_transform_os_ks[0].get_column(0) = os_ks_0.get_column(m_axisMap[0]);
	m_transform_os_ks[1].get_column(0) = os_ks_1.get_column(m_axisMap[0]);

	m_transform_os_ks[0].get_column(1) = os_ks_0.get_column(m_axisMap[2]);
	m_transform_os_ks[1].get_column(1) = os_ks_1.get_column(m_axisMap[2]);

	m_transform_os_ks[0].get_column(2) = os_ks_0.get_column(m_axisMap[1]);
	m_transform_os_ks[1].get_column(2) = os_ks_1.get_column(m_axisMap[1]);
}
