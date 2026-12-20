// mod "strafe": the yaw of the strafing hero = the yaw of his body
bool GetCharacterAy(ref character, ref float_ay)
{
	float ay = 0.0;
	if(SendMessage(character, "le", MSG_CHARACTER_GETAY, &ay) == 0) return false;
	ay = ay + Str_BodyOff(character);		// mod "strafe": the body of the strafing hero is turned (Location p86)
	float_ay = ay;
	return true;
}
