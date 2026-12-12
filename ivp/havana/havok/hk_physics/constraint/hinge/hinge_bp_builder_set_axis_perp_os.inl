void hk_Hinge_BP_Builder::set_axis_perp_os(int body, const hk_Vector3& axis_os)
{
	hk_Vector3 n_axis = axis_os;
	n_axis.normalize();
	m_hinge_bp.m_axis_perp_os[body] = n_axis;
}
