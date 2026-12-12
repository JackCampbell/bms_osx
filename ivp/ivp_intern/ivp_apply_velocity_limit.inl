void IVP_Core::apply_velocity_limit()
{
	IVP_Environment *env = environment;
	IVP_Anomaly_Limits *limits = env->get_anomaly_limits();
	bool bCheckFinite = false;
	if ( limits->get_max_velocity() > 0 )
	{
		float corev = this->speed.real_length();
		if ( corev > limits->get_max_velocity() )
		{
			this->speed.mult( limits->get_max_velocity() / corev );
			bCheckFinite = true;
		}
		corev = speed_change.real_length();
		if ( corev > limits->get_max_velocity() )
		{
			speed_change.mult( limits->get_max_velocity() / corev );
			bCheckFinite = true;
		}
	}
	if ( limits->get_max_angular_velocity_per_psi() > 0 )
	{
		float rotSpeed = rot_speed.real_length();
		float maxSpeed = limits->get_max_angular_velocity_per_psi() * env->get_inv_delta_PSI_time();
		if ( rotSpeed > maxSpeed )
		{
			rot_speed.mult( maxSpeed / rotSpeed );
			bCheckFinite = true;
		}
		rotSpeed = speed_change.real_length();
		if ( rotSpeed > maxSpeed )
		{
			rot_speed_change.mult( maxSpeed / rotSpeed );
			bCheckFinite = true;
		}
	}
#if CHECK_FINITE
	if ( bCheckFinite )
	{
		if ( !IsFinite(this->speed.k[0]) || !IsFinite(this->speed.k[1]) || !IsFinite(this->speed.k[2]) ||
			!IsFinite(this->speed_change.k[0]) || !IsFinite(this->speed_change.k[1]) || !IsFinite(this->speed_change.k[2]) )
		{
			DebuggerBreakIfDebugging();
			this->speed.set_to_zero();
			this->speed_change.set_to_zero();
			Warning("Infinite velocity on %s\n", this->objects.element_at(0)->name );
		}
		if ( !IsFinite(this->rot_speed.k[0]) || !IsFinite(this->rot_speed.k[1]) || !IsFinite(this->rot_speed.k[2]) ||
			!IsFinite(this->rot_speed_change.k[0]) || !IsFinite(this->rot_speed_change.k[1]) || !IsFinite(this->rot_speed_change.k[2]) )
		{
			DebuggerBreakIfDebugging();
			this->rot_speed.set_to_zero();
			this->rot_speed_change.set_to_zero();
			Warning("Infinite angular velocity on %s\n", this->objects.element_at(0)->name );
		}
	}
#endif
}
