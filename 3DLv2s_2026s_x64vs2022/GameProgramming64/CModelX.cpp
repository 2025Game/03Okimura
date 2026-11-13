#include <stdio.h>
#include <string.h>
#include "CModelX.h"
#include "glut.h"
#include <cstdio>
#include <ctype.h>

void CMesh::Init(CModelX* model)
{
	model->GetToken();

	if (!strchr(model->Token(), '{')) {
		model->GetToken();  //{
	}

	mVertexNum = atoi(model->GetToken());

	mpVertex = new CVector[mVertexNum];

	for (int i = 0; i < mVertexNum; i++) {
		mpVertex[i].X(atof(model->GetToken()));
		mpVertex[i].Y(atof(model->GetToken()));
		mpVertex[i].Z(atof(model->GetToken()));
	}
	mFaceNum = atoi(model->GetToken());
	mpVertexIndex = new int[mFaceNum * 3];
	for (int i = 0; i < mFaceNum * 3; i += 3) {
		model->GetToken();
		mpVertexIndex[i] = atoi(model->GetToken());
		mpVertexIndex[i + 1] = atoi(model->GetToken());
		mpVertexIndex[i + 2] = atoi(model->GetToken());
	}

#ifdef _DEBUG
	printf("VertexNum:%d\n", mVertexNum);

	for (int i = 0; i < mVertexNum; i++) {
		printf("%f %f %f\n",
			mpVertex[i].X(),
			mpVertex[i].Y(),
			mpVertex[i].Z());
	}
	printf("FaceNum:%d\n", mFaceNum);

	for (int i = 0; i < mFaceNum * 3; i += 3) {
		printf("%d %d %d\n",
			mpVertexIndex[i],
			mpVertexIndex[i + 1],
			mpVertexIndex[i + 2]);
	}
#endif
}

CMesh::~CMesh()
{
	SAFE_DELETE_ARRAY(mpVertex);
	SAFE_DELETE_ARRAY(mpVertexIndex);
}

CMesh::CMesh()
	: mVertexNum(0)
	, mpVertex(nullptr)
	, mFaceNum(0)
	, mpVertexIndex(nullptr)
{
}

char* CModelX::Token()
{
	return mToken;
}

bool CModelX::IsDelimiter(char c)
{
	if (isspace(c) != 0)
		return true;
	if (strchr(",;\"", c) != NULL)
		return true;
	return false;
}

char* CModelX::GetToken() {
	char* p = mpPointer;
	char* q = mToken;
	while (*p != '\0' && IsDelimiter(*p)) p++;
	if (*p == '{' || *p == '}') {
		*q++ = *p++;
	}
	else {
		while (*p != '\0' && !IsDelimiter(*p) && *p != '}')
			*q++ = *p++;
	}

	*q = '\0';
	mpPointer = p;	
	if (!strcmp("//", mToken)) {
		while (*p != '\0' && !strchr("\r\n", *p)) p++;
		mpPointer = p;
		return GetToken();
	}
	return mToken;
}


CModelX::CModelX()
	:mpPointer(nullptr)
{
	memset(mToken, 0, sizeof(mToken));
}

void CModelX::Load(const char* file) {
	std::printf("CModelX::Load() called\n");
	FILE* fp;
	fp = fopen(file, "rb");
	if (fp == NULL) {
		printf("fopen error:%s\n", file);
		return;
	}

	fseek(fp, 0L, SEEK_END);
	int size = ftell(fp);
	char* buf = mpPointer = new char[size + 1];
	fseek(fp, 0L, SEEK_SET);
	fread(buf, size, 1, fp);
	buf[size] = '\0';
	fclose(fp);

	while (*mpPointer != '\0') {
		GetToken();
		if (strcmp(mToken, "Frame") == 0) {
			new CModelXFrame(this);
		}
	}
	SAFE_DELETE_ARRAY(buf);
}

CModelXFrame::~CModelXFrame()
{
	//子フレームを全て解放する
	std::vector<CModelXFrame*>::iterator itr;
	for (itr = mChild.begin(); itr != mChild.end(); itr++) {
		delete* itr;
	}
	//名前のエリアを解放する
	SAFE_DELETE_ARRAY(mpName);
	if (mpMesh != nullptr) {
		delete mpMesh;
	}
}

CModelX::~CModelX()
{
	if (mFrame.size() > 0)
	{
		delete mFrame[0];
	}
}

void CModelX::SkipNode() {
	while (*mpPointer != '\0') {
		GetToken();
		if (strchr(mToken, '{')) break;
	}
	int count = 1;
	while (*mpPointer != '\0' && count > 0) {
		GetToken();
		if (strchr(mToken, '{')) count++;
		else if (strchr(mToken, '}')) count--;
	}
}

CModelXFrame::CModelXFrame(CModelX* model)
	: mpName(nullptr)
	, mIndex(0)
	, mpMesh(nullptr)
{
	mIndex = model->mFrame.size();
	model->mFrame.push_back(this);
	mTransformMatrix.Identity();
	model->GetToken();
	mpName = new char[strlen(model->mToken) + 1];
	strcpy(mpName, model->mToken);
	model->GetToken(); {
		while (*model->mpPointer != '\0') {
			model->GetToken();
			if (strchr(model->mToken, '}')) break;
			if (strcmp(model->mToken, "Frame") == 0) {
				mChild.push_back(
					new CModelXFrame(model));
			}
			else if (strcmp(model->mToken, "FrameTransformMatrix") == 0) {
				model->GetToken(); // {
				for (int i = 0; i < mTransformMatrix.Size(); i++) {
					mTransformMatrix.M()[i] = atof(model->GetToken());
				}
				model->GetToken(); // }
			}
			else if (strcmp(model->mToken, "Mesh") == 0) {
				mpMesh = new CMesh();
				mpMesh->Init(model);
			}
			else {
				model->SkipNode();
			}
		}

#ifdef _DEBUG
		printf("%s\n", mpName);
		for (int i = 0; i < mTransformMatrix.Size(); i++) {
			printf("%f ", mTransformMatrix.M()[i]);
			if (i % 4 == 3) printf("\n");
		}
#endif
	}
}



