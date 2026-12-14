#pragma once
#ifndef CMODELX_H
#define CMODELX_H
#include <vector>
#include "CMatrix.h"
#include "CVector.h"
#include "CMaterial.h"

#define MODEL_FILE "res\\sample.blend.x"

#define SAFE_DELETE_ARRAY(a){if(a)delete[]a;a=nullptr;}

class CMaterial;
class CMesh;
class CModelX;
class CModelXFrame;
class CSkinWeights;

class CSkinWeights {
	friend CModelX;
	friend CMesh;
public:
	CSkinWeights(CModelX* model);
	~CSkinWeights();
	const int& FrameIndex();
	const CMatrix& Offset();
private:
	char* mpFrameName;	//フレーム名
	int mFrameIndex;	//フレーム番号
	int mIndexNum;	//頂点番号数
	int* mpIndex;	//頂点番号配列
	float* mpWeight;	//頂点ウェイト配列
	CMatrix mOffset;	//オフセットマトリックス
};

class CMesh {
public:
	void Render();
	//コンストラクタ
	CMesh();
	//デストラクタ
	~CMesh();
	//読み込み処理
	void Init(CModelX* model);
private:
	std::vector<CSkinWeights*> mSkinWeights;//スキンウェイト
	int mMaterialNum;	//マテリアル数
	int mMaterialIndexNum;//マテリアル番号数（面数）
	int* mpMaterialIndex;	  //マテリアル番号
	std::vector<CMaterial*> mMaterial;//マテリアルデータ
	int mNormalNum;	//法線数
	CVector* mpNormal;//法線ベクトル
	int mFaceNum;       // 面数
	int* mpVertexIndex; // 面を構成する頂点インデックス
	int mVertexNum;	//頂点数
	CVector* mpVertex;	//頂点データ
};

class CModelXFrame {
	friend CModelX;
public:
	void Render();
	CModelXFrame(CModelX* model);
	~CModelXFrame();
private:
	CMesh* mpMesh;
	std::vector<CModelXFrame*> mChild;
	CMatrix mTransformMatrix;
	char* mpName;
	int mIndex;
};

class CModelX {
	friend CModelXFrame;
public:
	bool EOT(); // トークンが無くなったらtrue
	void Render();
	char* Token();
	void SkipNode();
	char* GetToken();
	CModelX();
	~CModelX();
	void Load(const char* file);
private:
	std::vector<CModelXFrame*> mFrame;
	bool IsDelimiter(char c);
	char* mpPointer;
	char mToken[1024];
};

#endif