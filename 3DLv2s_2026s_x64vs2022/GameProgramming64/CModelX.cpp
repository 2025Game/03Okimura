#include <stdio.h>
#include <string.h>
#include "CModelX.h"
#include "glut.h"
#include <cstdio>
#include <ctype.h>

void CModelX::Render() {
	for (size_t i = 0; i < mFrame.size(); i++) {
		mFrame[i]->Render();
	}
}

void CModelXFrame::Render() {
	if (mpMesh != nullptr)
		mpMesh->Render();
}

void CMesh::Render() {
	/* 頂点データ，法線データの配列を有効にする */
	glEnableClientState(GL_VERTEX_ARRAY);
	glEnableClientState(GL_NORMAL_ARRAY);

	/* 頂点データ，法線データの場所を指定する */
	glVertexPointer(3, GL_FLOAT, 0, mpVertex);
	glNormalPointer(GL_FLOAT, 0, mpNormal);

	/* 頂点のインデックスの場所を指定して図形を描画する 
	glDrawElements(GL_TRIANGLES, 3 * mFaceNum,
		GL_UNSIGNED_INT, mpVertexIndex);*/

		/* 頂点のインデックスの場所を指定して図形を描画する */
	for (int i = 0; i < mFaceNum; i++) {
		// マテリアルを適用する
		mMaterial[mpMaterialIndex[i]]->Enabled();

		glDrawElements(GL_TRIANGLES, 3,
			GL_UNSIGNED_INT, (mpVertexIndex + i * 3));
	}
	/* 頂点データ，法線データの配列を無効にする */
	glDisableClientState(GL_VERTEX_ARRAY);
	glDisableClientState(GL_NORMAL_ARRAY);
}

void CMesh::Init(CModelX* model)
{
	model->GetToken();

	if (!strchr(model->Token(), '{')) {
		model->GetToken();  //{
	}
	//頂点数の取得
	mVertexNum = atoi(model->GetToken());

	mpVertex = new CVector[mVertexNum];

	for (int i = 0; i < mVertexNum; i++) {
		mpVertex[i].X(atof(model->GetToken()));
		mpVertex[i].Y(atof(model->GetToken()));
		mpVertex[i].Z(atof(model->GetToken()));
	}
	//画数読み込み
	mFaceNum = atoi(model->GetToken());
	mpVertexIndex = new int[mFaceNum * 3];
	for (int i = 0; i < mFaceNum * 3; i += 3) {
		model->GetToken();
		mpVertexIndex[i] = atoi(model->GetToken());
		mpVertexIndex[i + 1] = atoi(model->GetToken());
		mpVertexIndex[i + 2] = atoi(model->GetToken());
	}
	//単語がある間繰り返し
	while (!model->EOT()) {
		model->GetToken();	//MeshNormals
		//}かっこの場合は終了
		if (strchr(model->Token(), '}'))
			break;
		if (strcmp(model->Token(), "MeshNormals") == 0) {
			model->GetToken();	// {
			//法線データ数を取得
			mNormalNum = atoi(model->GetToken());
			//法線のデータを配列に取り込む
			CVector* pNormal = new CVector[mNormalNum];
			for (int i = 0; i < mNormalNum; i++) {
				pNormal[i].X(atof(model->GetToken()));
				pNormal[i].Y(atof(model->GetToken()));
				pNormal[i].Z(atof(model->GetToken()));
			}
			//法線数=面数×３
			mNormalNum = atoi(model->GetToken()) * 3; //FaceNum
			int ni;
			//頂点毎に法線データを設定する
			mpNormal = new CVector[mNormalNum];
			for (int i = 0; i < mNormalNum; i += 3) {
				model->GetToken(); // 3
				ni = atoi(model->GetToken());
				mpNormal[i] = pNormal[ni];

				ni = atoi(model->GetToken());
				mpNormal[i + 1] = pNormal[ni];

				ni = atoi(model->GetToken());
				mpNormal[i + 2] = pNormal[ni];
			}
			delete[] pNormal;
			model->GetToken();	// }
		} // End of MeshNormals
		// MeshMaterialListのとき
		else if (strcmp(model->Token(), "MeshMaterialList") == 0) {
			model->GetToken(); // {
			// Materialの数
			mMaterialNum = atoi(model->GetToken());
			// FaceNum
			mMaterialIndexNum = atoi(model->GetToken());
			//マテリアルインデックスの作成
			mpMaterialIndex = new int[mMaterialIndexNum];
			for (int i = 0; i < mMaterialIndexNum; i++) {
				mpMaterialIndex[i] = atoi(model->GetToken());
			}
			//マテリアルデータの作成
			for (int i = 0; i < mMaterialNum; i++) {
				model->GetToken();	// Material
				if (strcmp(model->Token(), "Material") == 0) {
					mMaterial.push_back(new CMaterial(model));
				}
			}
			model->GetToken();	// } //End of MeshMaterialList
		} //End of MeshMaterialList
		//SkinWeightsのとき
		else if (strcmp(model->Token(), "SkinWeights") == 0) {
			//CSkinWeightsクラスのインスタンスを作成し、配列に追加
			mSkinWeights.push_back(new CSkinWeights(model));
		}
		else {
			//以外のノードは読み飛ばし
			model->SkipNode();
		}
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

#ifdef _DEBUG
	printf("NormalNum:%d\n", mNormalNum);

	for (int i = 0; i < mNormalNum; i++) {
		printf("%f %f %f\n",
			mpNormal[i].X(),
			mpNormal[i].Y(),
			mpNormal[i].Z());
	}
#endif
}

CSkinWeights::~CSkinWeights()
{
	SAFE_DELETE_ARRAY(mpFrameName);
	SAFE_DELETE_ARRAY(mpIndex);
	SAFE_DELETE_ARRAY(mpWeight);
}

CSkinWeights::CSkinWeights(CModelX* model)
	: mpFrameName(nullptr)
	, mFrameIndex(0)
	, mIndexNum(0)
	, mpIndex(nullptr)
	, mpWeight(nullptr)
{
	model->GetToken();	// {
	model->GetToken();	// FrameName
	//フレーム名エリア確保、設定
	mpFrameName = new char[strlen(model->Token()) + 1];
	strcpy(mpFrameName, model->Token());
	//頂点番号数取得
	mIndexNum = atoi(model->GetToken());
	//頂点番号数が0を超える
	if (mIndexNum > 0) {
		//頂点番号と頂点ウェイトのエリア確保
		mpIndex = new int[mIndexNum];
		mpWeight = new float[mIndexNum];
		//頂点番号取得
		for (int i = 0; i < mIndexNum; i++)
			mpIndex[i] = atoi(model->GetToken());
		//頂点ウェイト取得
		for (int i = 0; i < mIndexNum; i++)
			mpWeight[i] = atof(model->GetToken());
	}
	//オフセット行列取得
	for (int i = 0; i < 16; i++) {
		mOffset.M()[i] = atof(model->GetToken());
	}
	model->GetToken();	// }
#ifdef _DEBUG
	// SkinWeightsのフレーム名を表示
	printf("SkinWeights %s\n", mpFrameName);

	// 頂点番号と頂点ウェイトを表示
	for (int i = 0; i < mIndexNum; i++) {
		printf(" %d %f\n", mpIndex[i], mpWeight[i]);
	}

	// オフセット行列を表示
	for (int i = 0; i < 16; i++) {
		printf("%f ", mOffset.M()[i]);

		if (i % 4 == 3) {
			printf("\n");
		}
	}
#endif
}





CMesh::~CMesh()
{
	SAFE_DELETE_ARRAY(mpVertex);
	SAFE_DELETE_ARRAY(mpVertexIndex);
	SAFE_DELETE_ARRAY(mpNormal);
	SAFE_DELETE_ARRAY(mpMaterialIndex);
	for (size_t i = 0; i < mSkinWeights.size(); i++)
	{
		delete mSkinWeights[i];
	}
}

CMesh::CMesh()
	: mVertexNum(0)
	, mpVertex(nullptr)
	, mFaceNum(0)
	, mpVertexIndex(nullptr)
	, mNormalNum(0)
	, mpNormal(nullptr)
	, mMaterialNum(0)
	, mMaterialIndexNum(0)
	, mpMaterialIndex(nullptr)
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
bool CModelX::EOT()
{
	return (*mpPointer == '\0');
}



