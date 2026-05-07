export default {
  async fetch(request) {
	const GITHUB_USER = "JasonWong08";
    const REPO = "ESP32S3_OTA_Hello";
    const FILE_NAME = "ESP32S3_OTA_Hello.ino.bin";

    const { searchParams } = new URL(request.url);
    const currentVer = searchParams.get('current_ver');
    const LATEST_VER = "1.0.1"; // 这个可以从 GitHub API 获取

    if (currentVer === LATEST_VER) {
      // 如果设备已经是最新版，返回 304 (Not Modified)，ESP32 会显示 "no update"
      return new Response(null, { status: 304 });
    }

    const githubUrl = `https://github.com/${GITHUB_USER}/${REPO}/releases/latest/download/${FILE_NAME}`;
    return Response.redirect(githubUrl, 302);
  }
};
