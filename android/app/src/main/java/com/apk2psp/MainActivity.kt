package com.apk2psp

import android.app.Activity
import android.os.Bundle
import android.content.Intent
import android.net.Uri
import android.widget.Button
import android.widget.EditText
import android.widget.TextView
import android.widget.ProgressBar
import android.widget.Toast
import java.io.File

class MainActivity : Activity() {

    private lateinit var gameName: EditText
    private lateinit var fileInfo: TextView
    private lateinit var progress: ProgressBar

    private var apkUri: Uri? = null
    private var dataUri: Uri? = null

    companion object {
        init {
            System.loadLibrary("apk2psp")
        }
    }

    private external fun analyzeAPK(filePath: String): String
    private external fun createEmptyPBP(outputPath: String): Boolean

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)

        gameName = findViewById(R.id.gameName)
        fileInfo = findViewById(R.id.fileInfo)
        progress = findViewById(R.id.progress)

        findViewById<Button>(R.id.importApk).setOnClickListener {
            selectFile(1)
        }

        findViewById<Button>(R.id.importData).setOnClickListener {
            selectFile(2)
        }

        findViewById<Button>(R.id.analyze).setOnClickListener {
            val uri = apkUri

            if (uri == null) {
                Toast.makeText(this, "Importe um APK primeiro!", Toast.LENGTH_SHORT).show()
                return@setOnClickListener
            }

            try {
                progress.visibility = android.view.View.VISIBLE

                val apkFile = File(cacheDir, "jogo_importado.apk")

                contentResolver.openInputStream(uri)?.use { input ->
                    apkFile.outputStream().use { output ->
                        input.copyTo(output)
                    }
                } ?: throw Exception("Não foi possível abrir o APK.")

                val result = analyzeAPK(apkFile.absolutePath)
                fileInfo.text = result

                Toast.makeText(
                    this,
                    "APK enviado ao C++!",
                    Toast.LENGTH_LONG
                ).show()

            } catch (e: Exception) {
                fileInfo.text = "Erro na análise:\n${e.message}"
            } finally {
                progress.visibility = android.view.View.GONE
            }
        }

        findViewById<Button>(R.id.export).setOnClickListener {
            val intent = Intent(Intent.ACTION_CREATE_DOCUMENT)
            intent.addCategory(Intent.CATEGORY_OPENABLE)
            intent.type = "application/octet-stream"
            intent.putExtra(Intent.EXTRA_TITLE, "EBOOT.PBP")
            startActivityForResult(intent, 3)
        }
    }

    private fun selectFile(type: Int) {
        val intent = Intent(Intent.ACTION_OPEN_DOCUMENT)
        intent.type = if (type == 1) {
            "application/vnd.android.package-archive"
        } else {
            "*/*"
        }
        intent.addCategory(Intent.CATEGORY_OPENABLE)
        startActivityForResult(intent, type)
    }

    @Deprecated("Deprecated in Android API")
    override fun onActivityResult(
        requestCode: Int,
        resultCode: Int,
        data: Intent?
    ) {
        super.onActivityResult(requestCode, resultCode, data)

        if (resultCode != RESULT_OK || data?.data == null) return

        val uri = data.data!!

        when (requestCode) {
            1 -> {
                apkUri = uri
                fileInfo.text = "APK selecionado:\n$uri"
            }

            2 -> {
                dataUri = uri
                Toast.makeText(this, "Dados selecionados!", Toast.LENGTH_SHORT).show()
            }

            3 -> {
                val outputPath = cacheDir.absolutePath + "/EBOOT.PBP"
                val success = createEmptyPBP(outputPath)

                if (success) {
                    try {
                        contentResolver.openOutputStream(uri)?.use { output ->
                            File(outputPath).inputStream().use { input ->
                                input.copyTo(output)
                            }
                        }

                        Toast.makeText(
                            this,
                            "EBOOT.PBP exportado! (estrutura vazia de teste)",
                            Toast.LENGTH_LONG
                        ).show()

                    } catch (e: Exception) {
                        Toast.makeText(
                            this,
                            "Erro ao salvar: ${e.message}",
                            Toast.LENGTH_LONG
                        ).show()
                    }
                } else {
                    Toast.makeText(
                        this,
                        "Falha ao criar o PBP.",
                        Toast.LENGTH_LONG
                    ).show()
                }
            }
        }
    }
}
