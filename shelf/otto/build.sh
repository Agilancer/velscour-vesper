# Otto Matic: see shelf/pangea
. "$R/shelf/pangea/pangea.sh"; pangea OttoMatic 636056a92c1f276a5af5c3dc7df5c3cb952fd47a 69ee58bd06d4e9ab76b472c15ca5b6e06672be73; version src/Headers OttoMatic "Otto Matic" io.jor.ottomatic 4 0 2
# no keyboard or mouse to set up, no window, no screen to choose, no red and green glasses
S=src/Screens/SettingsScreen.c; cut $S '	{
		.type = kMenuItem_Submenu,
		.text = STR_CONFIGURE_KEYBOARD' '	{
		.type = kMenuItem_Submenu,
		.text = STR_CONFIGURE_GAMEPAD'; cut $S '	{
		.type = kMenuItem_Cycler,
		.text = STR_FULLSCREEN' '	{
		.type = kMenuItem_Action,
		.text = STR_BACK'; sed -i 's/^\(Boolean.*gUserPrefersGamepad = \)false;/\1true;/' src/System/Input.c
# the ground and the models stay with the graphics chip (still.h); no asking after every stroke whether it went well
M=src/3D/MetaObjects.c; still src/Headers $M; T=src/Terrain/Terrain.c
swap $M 'Boolean		useTexture = false, multiTexture = false;' 'Boolean		useTexture = false, multiTexture = false; MOVertexArrayData lies = *data; const void *list[] = {data->points, data->normals, data->uvs[0], data->colorsByte, data->colorsFloat, data->numMaterials > 1 ? data->uvs[1] : NULL}; static const int size[] = {12, 12, 8, 4, 16, 8};
	const int still = data->numMaterials > 2 ? 0 : still_bind(data->numPoints, data->numTriangles * 3, data->triangles->vertexIndices, 6, list, size); if (still) { lies.points = (void *)list[0]; lies.normals = (void *)list[1]; lies.uvs[0] = (void *)list[2]; lies.uvs[1] = (void *)list[5]; lies.colorsByte = (void *)list[3]; lies.colorsFloat = (void *)list[4]; lies.triangles = NULL; data = &lies; }'
swap $M 'GL_UNSIGNED_INT,&data->triangles[0]);' 'still ? GL_UNSIGNED_SHORT : GL_UNSIGNED_INT, data->triangles); if (still) still_done();'
swap $T '		meshPtr->points			= coordPtr;' '		meshPtr->points			= coordPtr; still_keep(coordPtr);'; swap $T '	vertexPointList 		= meshData->points;									// get ptr to points list
	vertexColorList' '	vertexPointList 		= meshData->points; still_change(vertexPointList);
	vertexColorList'; swap $T '	vertexPointList 		= meshData->points;									// get ptr to points list
	vertexNormals' '	vertexPointList 		= meshData->points; still_change(vertexPointList);
	vertexNormals'
game otto src "-DGL_SILENCE_DEPRECATION"; cp -r Data "$O/"; licence LICENSE.md
